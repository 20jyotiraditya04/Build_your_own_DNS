#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <bits/stdc++.h>


using namespace std;


int main(int argc, char* argv[]) {
    // Flush after every std::cout / std::cerr
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;


    // Disable output buffering
    setbuf(stdout, NULL);
    
    // You can use print statements as follows for debugging, they'll be visible when running tests.
    std::cout << "Logs from your program will appear here!" << std::endl;
    
    // TODO: Uncomment the code below to pass the first stage
    int udpSocket;
    struct sockaddr_in clientAddress;
    
    udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket == -1) {
       std::cerr << "Socket creation failed: " << strerror(errno) << "..." << std::endl;
       return 1;
    }
    
    // Since the tester restarts your program quite often, setting REUSE_PORT
    // ensures that we don't run into 'Address already in use' errors
    int reuse = 1;
    if (setsockopt(udpSocket, SOL_SOCKET, SO_REUSEPORT, &reuse, sizeof(reuse)) < 0) {
        std::cerr << "SO_REUSEPORT failed: " << strerror(errno) << std::endl;
        return 1;
    }
    
    sockaddr_in serv_addr = { .sin_family = AF_INET,
        .sin_port = htons(2053),
        .sin_addr = { htonl(INADDR_ANY) },
    };
    
   if (bind(udpSocket, reinterpret_cast<struct sockaddr*>(&serv_addr), sizeof(serv_addr)) != 0) {
       std::cerr << "Bind failed: " << strerror(errno) << std::endl;
       return 1;
    }
    

    std::string resolver_ip="127.0.0.1";
    int resolver_port=53;
    for(int i=0;i<argc;i++)
    {
        if(std::strcmp(argv[i],"--resolver")==0 && i+1<argc)
        {
            std::string resolver_addr=argv[i+1];
            size_t colon_pos=resolver_addr.find(":");
            if(colon_pos!=std::string::npos)
            {
                resolver_ip=resolver_addr.substr(0,colon_pos);
                resolver_port=stoi(resolver_addr.substr(colon_pos+1));
            }
            else
            {
                resolver_ip=resolver_addr;
            }
            break;
        }
    }

    struct sockaddr_in Resolver_in{};
    Resolver_in.sin_family=AF_INET;
    Resolver_in.sin_port=htons(resolver_port);
    inet_pton(AF_INET,resolver_ip.c_str(),&Resolver_in.sin_addr);

    int bytesRead;
    unsigned char buffer[512];
    socklen_t clientAddrLen = sizeof(clientAddress);
    
    while (true) {
        // Receive data
        bytesRead = recvfrom(udpSocket, buffer, sizeof(buffer), 0, reinterpret_cast<struct sockaddr*>(&clientAddress), &clientAddrLen);
        if (bytesRead == -1) {
            perror("Error receiving data");
            break;
        }
        
        buffer[bytesRead] = '\0';
        std::cout << "Received " << bytesRead << " bytes: " << buffer << std::endl;
        
        // Create an empty response
        //    char response[1] = { '\0' };
        unsigned char c0=buffer[0];
        unsigned char c1=buffer[1];
        unsigned char c2=1<<7;
        unsigned char opcode=(buffer[2]>>3)&0x0F;
        unsigned char c3=0x00;
        if(opcode!=0)
        {
            c3=4;
        }
       c2|=(buffer[2]&0x79);
       unsigned char header[12] = {
            c0, c1,             // PID
            c2, c3,             // 
            buffer[4], buffer[5],         // QDCOUNT
            buffer[4], buffer[5],         // ANCOUNT
            0x00, 0x00,         // NSCOUNT
            0x00, 0x00          // ARCOUNT
        };
        int QDCOUNT=header[4]*256+header[5];

        int current_idx=12;

        for(int i=0;i<QDCOUNT;i++)
        {
            while(buffer[current_idx]!=0x00)
            {
                unsigned char label_len=buffer[current_idx];
                current_idx+=label_len+1;
            }
            current_idx+=1;
            current_idx+=4;
        }
        int total_question_size=current_idx-12;
        unsigned char question[total_question_size];
        memcpy(question,&buffer[12],total_question_size);


        int clientsocket=socket(AF_INET, SOCK_DGRAM, 0);
        vector<unsigned char> all_collected_answers;
        int q_offset=12;
        for(int i=0;i<QDCOUNT;i++)
        {
            int start=q_offset;
            while(buffer[q_offset]!=0x00)
            {
                q_offset+=buffer[q_offset]+1;
            }
            q_offset+=5;
            int single_q_len=q_offset-start;
            unsigned char forward_header[12]={
                c0,c1,
                static_cast<unsigned char>(buffer[2]&0x01),0x00,
                0x00,0x01,
                0x00,0x00,
                0x00,0x00,0x00,0x00
            };
            vector<unsigned char> forward_packet;
            forward_packet.insert(forward_packet.end(),forward_header,forward_header+12);
            forward_packet.insert(forward_packet.end(),&buffer[start],&buffer[start]+single_q_len);

            sendto(clientsocket, forward_packet.data(), forward_packet.size(), 0, reinterpret_cast<struct sockaddr*>(&Resolver_in),sizeof(Resolver_in));


            char resolve_reply[512];
            struct sockaddr from_resolver{};
            socklen_t resolver_len=sizeof(from_resolver);
            int reply_size=recvfrom(clientsocket, resolve_reply,sizeof(resolve_reply),0,reinterpret_cast<struct sockaddr*>(&from_resolver),&resolver_len);

            if(reply_size>(12+single_q_len))
            {
                int answer_start_offset=12+single_q_len;
                all_collected_answers.insert(all_collected_answers.end(),resolve_reply+answer_start_offset,resolve_reply+reply_size);
            }

        }
        close(clientsocket);

        u_int32_t total_size=12 + sizeof(question)+all_collected_answers.size();
        unsigned char fullResponse[total_size];
        std::memcpy(fullResponse, header, 12);
        std::memcpy(fullResponse + 12, question, sizeof(question));
        std::memcpy(fullResponse+12+sizeof(question),all_collected_answers.data(),all_collected_answers.size());
       // Send response
       if (sendto(udpSocket, fullResponse, total_size, 0, reinterpret_cast<struct sockaddr*>(&clientAddress), sizeof(clientAddress)) == -1) {
           perror("Failed to send response");
       }
   }

   close(udpSocket);

    return 0;
}
