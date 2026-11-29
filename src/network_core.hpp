#include <functional>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <assert.h>
#include <unordered_map>
#include <vector>
#include <iostream>
#include <map>

#ifndef CAMERA_H

    #define CAMERA_H
    #define UDP_PORT 6723
    #define TCP_PORT 6722

    struct SpraySignal{
        int relay_idx;
        int idx_in_relay;
        int socket_fd; // points to ip and port of relay
        bool signal;
    };

    struct EthernetRelay{
        int idx;
        int socket_fd;
        std::vector<int> sols;
    };

    struct Camera{
        int idx;
        float height_from_gnd;
        std::vector<int> sols;
    };

    struct Solenoid{
        EthernetRelay* relay;
        int idx_in_relay;
        Camera* cam;
        int idx_in_cam;
    };

    const std::unordered_map<int, const char*> IP_MAP = {
        {0, "169.254.77.79"},
        {1, "192.168.0.101"},
        {2, "192.168.0.102"},
        {3, "192.168.0.103"},
        {4, "192.168.0.104"},
        {5, "192.168.0.105"},
        {6, "192.168.0.106"},
        {7, "192.168.0.107"},
        {8, "192.168.0.108"},
        {9, "192.168.0.109"},
        {10, "192.168.0.110"},
        {11, "192.168.0.111"},
    };

    /* dictionary of keys for turning relays 0-11 ON */
    const std::unordered_map<int, const unsigned short> RELAY_ON_KEY =
    {
        {1, 12593},
        {2, 12849},
        {3, 13105},
        {4, 13361},
        {5, 13617},
        {6, 13873},
        {7, 14129},
        {8, 14385},
        /*{1, '11'},
        {2, '21'},
        {3, '31'},
        {4, '41'},
        {5, '51'},
        {6, '61'},
        {7, '71'},
        {8, '81'},
        {1, '11'},
        {2, '12'},
        {3, '13'},
        {4, '14'},
        {5, '15'},
        {6, '16'},
        {7, '17'},
        {8, '18'},*/
    };

    /* dictionary of keys for turning relays 0-11 OFF */
    const std::unordered_map<int, const unsigned short> RELAY_OFF_KEY =
    {
        {1, 12594},
        {2, 12850},
        {3, 13106},
        {4, 13362}, 
        {5, 13618},
        {6, 13874},
        {7, 14130},
        {8, 14386},
        /* {1, '12'},
         {2, '22'}, 
         {3, '32'},
         {4, '42'},
         {5, '52'},
         {6, '62'},
         {7, '72'},
         {8, '82'},
         {1, '21'},
         {2, '22'}, 
         {3, '23'},
         {4, '24'},
         {5, '25'},
         {6, '26'},
         {7, '27'},
         {8, '28',},*/
    };

#endif

// Networking
int init_socket(const char* ip, int port);
void relay_serial(char* message, int socket);
std::vector<unsigned char> send_relay(SpraySignal* signal);

void turn_off_relays(std::vector<EthernetRelay>& relays);
void turn_on_relays(std::vector<EthernetRelay>& relays);
void open_valves_in_cam(std::map<int, Solenoid>& sols, Camera* cam);
void close_valves_in_cam(std::map<int, Solenoid>& sols, Camera* cam);
