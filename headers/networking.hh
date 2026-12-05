#pragma once

#include <vector>
#include "headers/packet.hh"
#include "headers/playback.hh"

/* googled and included basic networking headers for most functions */
#include <sys/types.h>   // Basic system data types (best practice for older POSIX compatibility)
#include <sys/socket.h>  // socket(), bind(), sendto(), recvfrom(), SOCK_DGRAM, AF_INET/AF_INET6
#include <netdb.h>       // getaddrinfo(), freeaddrinfo(), struct addrinfo
#include <arpa/inet.h>   // htons(), ntohs(), inet_pton(), inet_ntop() (also pulls in <netinet/in.h>)
#include <poll.h>           
#include <unistd.h>      // close()

class Controller;

enum class Role {
    UNSET, MASTER, PEER
};

class Networking {
private:
    int sockfd_ = -1;

public: 
    int setup_master(Controller& controller);
    int setup_peer(Controller& controller, const char* node);
    int get_socket_fd();
    // Role get_role();

    int peer_connecting(Controller& controller, Playback& playback); 
    int peer_ping_pong(Controller& controller, Playback& playback); 
    void decode_packet(Packet* p, const char* buf, size_t buf_size); 
    int get_packet(Packet* p, sockaddr_in* sender) ;
    int send_packet(Packet* p, sockaddr_in* receiver);

    // void set_role(Role r);
};