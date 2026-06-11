#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main() {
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
        // 4. Combine into final response
        unsigned char metadata[]={
            0xc0,0x0c,
            0x00,0x01,
            0x00,0x01,
            0x00,0x00,0x01,0x2c,
            0x00,0x04,
            0xd8,0x96,0x01,0x01
        };
        int answer_size=QDCOUNT*sizeof(metadata);
        unsigned char answer[answer_size];
        int idx=0;
        for(int i=0;i<QDCOUNT;i++)
        {
            idx=i*sizeof(metadata);
            memcpy(answer+idx,metadata,sizeof(metadata));
        }
        u_int32_t total_size=12 + sizeof(question)+sizeof(answer);
        unsigned char fullResponse[total_size];
        std::memcpy(fullResponse, header, 12);
        std::memcpy(fullResponse + 12, question, sizeof(question));
        std::memcpy(fullResponse+12+sizeof(question),answer,sizeof(answer));
       // Send response
       if (sendto(udpSocket, fullResponse, total_size, 0, reinterpret_cast<struct sockaddr*>(&clientAddress), sizeof(clientAddress)) == -1) {
           perror("Failed to send response");
       }
   }

   close(udpSocket);

    return 0;
}
