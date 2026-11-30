#include "headers/networking.hh"
#include <chrono>

/* note: in my setup, any function (written by me in this class) returning 0 is BAD. 
 * I have come to realize that this isn't typical for netwokring code
 * but I'm sticking with it since I'm in too deep. 
 */


/* IMPORTANT: MESSAGE TYPES. 1-byte string to start payload
 * "H": HELLO
 * "W": WELCOME
 * "P": PING
 * "I": INTENT
 */







/*
constructor and destructor (which closes socket)

*/

constexpr const char *port_num = "6767";

int Networking::setup_master() {
    role_ = Role::MASTER;

    /* convert hostname and service into socket usable struct */
    int status;
    struct addrinfo hints;
    struct addrinfo *servinfo; // will point to the results

    memset(&hints, 0, sizeof hints); // make sure the struct is empty
    hints.ai_family = AF_INET;       // Ipv4 for simplicity
    hints.ai_socktype = SOCK_DGRAM;  // UDP 
    hints.ai_flags = AI_PASSIVE;     // fill in my IP for me

    /* gets us our addr to make socket and bind to */
    if ((status = getaddrinfo(NULL, port_num, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 0;
    }

    /* create socket */
    sockfd_ = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (sockfd_ == -1) {
        fprintf(stderr, "error in creating master socket");
        freeaddrinfo(servinfo); 
        return 0;
    }

    /* bind socket to the port */
    int b;
    b = bind(sockfd_, servinfo->ai_addr, servinfo->ai_addrlen);
    if (b == -1) {
        fprintf(stderr, "error in binding master");
        freeaddrinfo(servinfo); 
        close(sockfd_);
        return 0;
    }

    freeaddrinfo(servinfo);
    return 1;
}

int Networking::setup_peer(const char* node) {
    role_ = Role::PEER;

    int status;
    struct addrinfo hints;
    struct addrinfo *servinfo; // will point to the results

    memset(&hints, 0, sizeof hints); // make sure the struct is empty
    hints.ai_family = AF_INET;       // Ipv4 for simplicity
    hints.ai_socktype = SOCK_DGRAM;  // UDP 
    hints.ai_flags = AI_NUMERICHOST; // use supplied !!!!!!

    /* gets us destination addr */
    if ((status = getaddrinfo(node, port_num, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 0;
    }

    sockfd_ = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    if (sockfd_ == -1) {
        fprintf(stderr, "error in creating master socket");
        freeaddrinfo(servinfo); return 0;
    }

    master_addr_len_ = servinfo->ai_addrlen;
    memcpy(&master_addr_, servinfo->ai_addr, master_addr_len_);

    freeaddrinfo(servinfo);

    /* we block here to establish a connection with the master. if master
     * doesn't exist, we trigger a timeout to return error. 
     * 
     * the connection involves sending HELLO segments and receiving WELCOME 
     * segments.
     */

    struct pollfd pfds[1];
    pfds[0].fd = sockfd_;
    pfds[0].events = POLLIN;

    int max_attempts = 8;
    std::string msg = "H"; /* HELLO */
    std::array<std::byte, 1500> buf;

    struct sockaddr from;
    socklen_t from_len;

    for (int i = 0; i < max_attempts; i++) { 
        int sto = sendto(sockfd_, msg.data(), msg.size(), 0, 
            reinterpret_cast<sockaddr*>(&master_addr_), master_addr_len_);
        if (sto == -1) {
            fprintf(stderr, "error sending HELLO");
        }

        int num_events = poll(pfds, 1, 500);
        if (num_events == -1) {
            fprintf(stderr, "error in peer polling");
        }
        else if (num_events != 0) {
            int bytes_rec = recvfrom(sockfd_, buf.data(), buf.size(), 0, &from, &from_len);

            if (bytes_rec > 0 &&
                from.sin_addr.s_addr == master_addr_.sin_addr.s_addr && 
                from.sin_port == master_addr_.sin_port) {

                std::string_view packet(reinterpret_cast<const char*>(buf.data()), 
                    static_cast<size_t>(bytes_rec));
                
                if (packet.starts_with("W")) { /* WELCOME */
                    // maybe get playback as a parameter to set it up with basics 
                    return 1;
                }
            }
            continue;
        }
    }

    return 0;
}

int Networking::get_socket_fd() {
    return sockfd_;
}
