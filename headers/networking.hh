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
    Role role_ = Role::UNSET; /* 1 for master, 2 for peer */

    int seq_no_ = 0;

    struct sockaddr_in master_addr_{}; /* ipv4 only */
    socklen_t master_addr_len_ = 0;

    std::vector<struct sockaddr_in> peer_addrs_{}; 
    std::vector<socklen_t> peer_addrs_len_{};

public: 
    int setup_master();
    int setup_peer(const char* node);
    int get_socket_fd();
    Role get_role();

    int peer_connecting(Controller& controller, Playback& playback); 
    void decode_packet(Packet* p, const char* buf, size_t buf_size); 
    int get_packet(Packet* p, sockaddr_in* sender) ;
    int send_packet(Packet* p, sockaddr_in* receiver);
    void set_role(Role r);
};