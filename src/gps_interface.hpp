#include <nmeaparse/NMEACommand.h>
#include <nmeaparse/NMEAParser.h>
#include <nmeaparse/nmea.h>
#include <iostream>
#include <serial/serial.h>
#include <serial/v8stdint.h>
#include <stdio.h>
#include <thread>

#ifndef GPS_H
#define GPS_H
class GPS {
  private:
    static inline float latest_speed;
    static inline std::thread gps_thread;
    /* Gets the speed from the GPS device */
    static void _read_speed_from_sensor() 
    {
      nmea::NMEAParser parser;
      nmea::GPSService gps(parser);

      std::string port = "/dev/ttyACM0"; // run following command to find the GPS
                                        // port: $ dmesg | grep tty
      uint32_t baud = 115200;
      serial::Serial my_serial(port, baud, serial::Timeout::simpleTimeout(1000));
      if (my_serial.isOpen()) {
        int count=0;
        while (true) {
          bool continue_search = true;
          
          while (continue_search) {
            try {
              std::string rmc = my_serial.readline(65536, "\n");
              parser.readLine(rmc);
              try {
                latest_speed = gps.fix.speed * 0.277777777;
                count++;
                if (count%20==0){
                  std::cout << "GPS Sensor Speed = " << latest_speed << std::endl;
                }
                continue_search = false;
              } catch (const std::exception &e) {
                std::cout << "Error occured while reading speed." << '\n';
                std::cerr << e.what() << '\n';
              }
            } catch (const std::exception &e) {
              std::cout << "Error occured while reading from serial." << '\n';
              std::cerr << e.what() << '\n';
            }
          }
        }
      }
    }
    
  public:
    static void spawn_thread() {
        gps_thread = std::thread(_read_speed_from_sensor);
    }
    static float get_latest_speed() { return latest_speed; }
    static std::thread *get_thread() { return &gps_thread; }
}; // Class GPS

#endif
