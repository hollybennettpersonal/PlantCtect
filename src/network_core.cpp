#include "network_core.hpp"

/* Create and bind UDP socket to IP */
int init_socket(const char *ip, int port)
{
    int _sock = socket(AF_INET, SOCK_DGRAM, 0);
    assert(_sock != -1);

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr(ip);
    address.sin_port = htons(port);

    int addrlen = sizeof(address);
    int _connect = connect(_sock, (struct sockaddr*) &address, addrlen); // This was supposed to be connect() not bind().
    assert(_connect != 1);

    printf("socket %d created with IP: %s:%d\n", _sock, ip, port);
    return _sock;
}


/*  
    Simple method to create and send spray signal.
    It may block other calls, but I don't imagine it taking that long. 
    Switched to UDP socket messages
*/
std::vector<unsigned char> send_relay(SpraySignal *signal)
{
    const unsigned short message = signal->signal ? RELAY_ON_KEY.at(signal->idx_in_relay + 1) : RELAY_OFF_KEY.at(signal->idx_in_relay + 1);
    std::vector<unsigned char>  buffer(64);
    size_t len_mess = sizeof(message);
    size_t len_buff = sizeof(buffer);
    ssize_t _send = send(signal->socket_fd, &message, len_mess, 0);
    //What does this line mean?
    // This line is checking two things:
    // 1. If the message itself was sent correctly
    // 2. If the entire message was sent.  The function send() returns the number of bytes sent.
    assert(_send != -1 && (ssize_t) len_mess == _send);
    return buffer;
}

// Method to turn off all relays with TCP connection for reliability
void turn_off_relays(std::vector<EthernetRelay> &relays)
{
    for(int i = 0; i < relays.size(); i++)
    {
        int relay_idx = relays[i].idx;
        int _sock = socket(AF_INET, SOCK_STREAM, 0);
        assert(_sock != -1);

        struct sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = inet_addr(IP_MAP.at(relay_idx));
        address.sin_port = htons(TCP_PORT);

        int addrlen = sizeof(address);
        int _connect = connect(_sock, (struct sockaddr *)&address, addrlen);

        assert(_connect == 0);

        for(int i = 1; i < 9; i++)
        {
            const unsigned short message = RELAY_OFF_KEY.at(i);
            std::vector<unsigned char>  buffer(64);
            size_t len_mess = sizeof(message);
            size_t len_buff = sizeof(buffer);
            ssize_t _send = send(_sock, &message, len_mess, 0);
            assert(_send != -1 && (ssize_t) len_mess == _send);
            ssize_t _recv = recv(_sock, buffer.data(), len_buff, 0);
            assert(_recv != -1);
            std::cout << "received " <<(int) buffer[0] << ":" << (int) buffer[1]<< ":" << (int) buffer[2]<< ":" << buffer[3] <<std::endl;
        }
        int socket_close = shutdown(_sock,SHUT_RDWR);
        assert(socket_close == 0);
    }
}

// Method to turn on all relays with TCP connection for reliability
void turn_on_relays(std::vector<EthernetRelay> &relays)
{
    for(int i = 0; i < relays.size(); i++)
    {
        int relay_idx = relays[i].idx;
        int _sock = socket(AF_INET, SOCK_STREAM, 0);
        assert(_sock != -1);

        struct sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = inet_addr(IP_MAP.at(relay_idx));
        address.sin_port = htons(TCP_PORT);

        int addrlen = sizeof(address);
        int _connect = connect(_sock, (struct sockaddr *)&address, addrlen);

        assert(_connect == 0);

        for(int i = 1; i < 9; i++)
        {
            const unsigned short message = RELAY_ON_KEY.at(i);
            std::vector<unsigned char>  buffer(64);
            size_t len_mess = sizeof(message);
            size_t len_buff = sizeof(buffer);
            ssize_t _send = send(_sock, &message, len_mess, 0);
            assert(_send != -1 && (ssize_t) len_mess == _send);
            ssize_t _recv = recv(_sock, buffer.data(), len_buff, 0);
            assert(_recv != -1);
            std::cout << "received " <<(int) buffer[0] << ":" << (int) buffer[1]<< ":" << (int) buffer[2]<< ":" << buffer[3] <<std::endl;
        }
        int socket_close = shutdown(_sock,SHUT_RDWR);
        assert(socket_close == 0);
    }
}


void open_valves_in_cam(std::map<int, Solenoid>& sols, Camera* cam)
{
	std::cout << "Opening all valves for camera " << cam->idx << std::endl;
    for(auto a: cam->sols)
	{
		int idx_in_relay = sols.at(a).idx_in_relay;
		const unsigned short message = RELAY_OFF_KEY.at(idx_in_relay);

		std::vector<unsigned char> buffer[64];
        size_t len_buff = sizeof(buffer);
		size_t len_mess = sizeof(message);

		int socket_fd = sols.at(a).relay->socket_fd;

		ssize_t _send = send(socket_fd, &message, len_mess, 0);
        assert(_send != -1 && (ssize_t) len_mess == _send);
	}
}

void close_valves_in_cam(std::map<int, Solenoid>& sols, Camera* cam)
{
    std::cout << "Closing all valves for camera " << cam->idx << std::endl;
    for(auto a: cam->sols)
	{
		int idx_in_relay = sols.at(a).idx_in_relay;
		const unsigned short message = RELAY_ON_KEY.at(idx_in_relay);

		std::vector<unsigned char> buffer[64];
        size_t len_buff = sizeof(buffer);
		size_t len_mess = sizeof(message);

		int socket_fd = sols.at(a).relay->socket_fd;

		ssize_t _send = send(socket_fd, &message, len_mess, 0);
        assert(_send != -1 && (ssize_t) len_mess == _send);
	}
}