#include "headers/networking.hh"
#include "headers/controller.hh"
#include <chrono>
#include <algorithm>

/* note: in my setup, any function (written by me in this class) returning 0 is BAD. 
 * I have come to realize that this isn't typical for netwokring code
 * but I'm sticking with it since I'm in too deep. 
 */




/*
MUST DO;
- constructor and destructor (which closes socket)


*/

constexpr const char* port_num = "6767";

int Networking::setup_master(Controller& controller) {
    controller.set_role(Role::MASTER);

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


/*
sets up the peer basics and completes the HELLO and WELCOME 
sequence to set up initial state before main loop runs.


*/
int Networking::setup_peer(Controller& controller, const char* node) {
    controller.set_role(Role::PEER);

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

    socklen_t& master_addr_len = controller.get_master_addr_len();
    struct sockaddr_in& master_addr = controller.get_master_addr(); /* ipv4 only */

    master_addr_len = servinfo->ai_addrlen;
    memcpy(&master_addr, servinfo->ai_addr, master_addr_len);

    freeaddrinfo(servinfo);
    return 1;
}

int Networking::get_socket_fd() {
    return sockfd_;
}


/*
establish connection
*/
int Networking::peer_connecting(Controller& controller, Playback& playback) {
    struct pollfd pfds[1];
    pfds[0].fd = sockfd_;
    pfds[0].events = POLLIN;

    int max_attempts = 8;

    /* HELLO initiation */
    Packet hello_packet;
    hello_packet.packet_type_ = PacketType::HELLO;
    hello_packet.seqno_ = controller.get_seqno();
    controller.update_seqno();

    Packet welcome_packet;

    for (int i = 0; i < max_attempts; i++) {
        struct sockaddr_in master_addr = controller.get_master_addr();
        send_packet(&hello_packet, &master_addr);

        int num_replies = poll(pfds, 1, 500);

        /* receive WELCOME */
        if (num_replies > 0) {
            int err_check = controller.process_peer_input(playback, *this);
            if (err_check == 0) {
                return 0;
            }
            return 1;
        }
    }

    return 0;
}


int Networking::peer_ping_pong(Controller& controller, Playback& playback) {
    struct pollfd pfds[1];
    pfds[0].fd = sockfd_;
    pfds[0].events = POLLIN;

    int total_pongs = 100;

    for (int i = 0; i < total_pongs; i++) {
        Packet ping_packet;
        ping_packet.packet_type_ = PacketType::PING;
        ping_packet.ping_frame_ = playback.get_grid().get_total_frame_counter();
        ping_packet.seqno_ = controller.get_seqno();
        controller.update_seqno();

        struct sockaddr_in master_addr = controller.get_master_addr();
        send_packet(&ping_packet, &master_addr);

        int num_replies = poll(pfds, 1, 500);

        /* rec PONG */
        if (num_replies > 0) {
            int err_check = controller.process_peer_input(playback, *this);
            if (err_check == 0) {
                return 0;
            }
        }
    }
    return 1;
}

void Networking::decode_packet(Packet* p, const char* buf, size_t buf_size) {
    buf_size = std::min(buf_size, sizeof(Packet));
    memcpy(p, buf, buf_size);
}


/*
processes the raw struct which is in little endian format
(since most x86 and arm processors are little endian)

traditionally networking is supposed to use big endian but 
I did this simple version for now.
*/
int Networking::get_packet(Packet* p, sockaddr_in* sender) {
    /* receiving buffer */
    const size_t buf_size = 1500;
    std::array<std::byte, buf_size> buf;

    socklen_t from_len = sizeof(sockaddr_in);

    int bytes_rec = recvfrom(sockfd_, buf.data(), buf_size, 0, 
        reinterpret_cast<sockaddr*>(sender), &from_len);

    if (bytes_rec > 0) {
        const char* casted_buf = reinterpret_cast<const char*>(buf.data());
        decode_packet(p, casted_buf, bytes_rec);
        return 1;
    }

    return 0;
}

int Networking::send_packet(Packet* p, sockaddr_in* receiver) {
    int sto = sendto(sockfd_, p, sizeof(Packet), 0, 
        reinterpret_cast<sockaddr*>(receiver), sizeof(sockaddr_in));
    if (sto == -1) {
        fprintf(stderr, "error sending packet from PEER to MASTER");
        return 0;
    }
    return 1;
}
