/* 
 * File:   gps.hpp
 * Author: Alex Ivanov
 *
 * class to get gps from serial, send to http, set local files, expose it to monitor
 *
 check sentenses:
NMEA string: $GPVTG,273.7,T,272.4,M,0.7,N,1.3,K,A*24
NMEA string: $GPRMC,000059.00,A,2504.233108,N,05508.624596,E,0.7,273.7,150419,1.2,E,A*3E
NMEA string: $GPGSA,A,2,01,10,11,18,23,26,31,32,,,,,1.3,1.1,0.8*36
NMEA string: $GPGSV,4,1,15,01,56,288,32,03,31,322,16,10,09,108,22,11,40,248,35*71
NMEA string: $GPGSV,4,2,15,14,32,036,17,16,04,161,17,18,62,222,19,22,51,337,15*7F
NMEA string: $GPGSV,4,3,15,23,22,267,31,26,16,133,18,31,55,059,17,32,19,047,26*77
NMEA string: $GPGSV,4,4,15,08,06,210,,46,,,34,49,,,34*4F
NMEA string: $GPGGA,000100.00,2504.235041,N,05508.625884,E,1,08,1.2,162.0,M,-26.0,M,,*45
NMEA string: $GNGNS,000100.00,2504.235041,N,05508.625884,E,AAN,09,1.2,162.0,-26.0,,*3E

 */

/*
TODO:
*/
#include "log.hpp"
#include "serial.hpp"       //serial port
#include "nmea.hpp"         //gps

#include "uci.hpp"          //uci
#include "url.hpp"          //url of the srv
#include "httplib.h"        //http client
#include <json-c/json.h>

#include <fstream>
#include <queue>

#include <memory>

using std::queue;
using std::fstream;
using std::shared_ptr;

u8 gps_disable=0;
//pair of coordinates
class gps{
public:
    class GPSMonException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "gpsmon";
        }
    };
    
    double lat;
    double lon;
    double alt;
    double speed;
    double dir;
    time_t stamp;
    
private:

    time_t NextGPS_;
    u16 GPSInterim_;
    bool fake_;
    string coord_file_, fix_file_;
    
    serial::options serops_;
    NMEAParser::options gpsops_;
    shared_ptr<NMEAParser> gpsparser_;
    shared_ptr<serial> gpsdev_;
    
    //--------------------------------------------------------------------------
    //handler of GPS events
    void fixhandler_(GPSFix& fix){
        time_t ct = time(NULL);
        
        lat = fix.latitude;
        lon = fix.longitude;
        alt = fix.altitude;
        speed = fix.speed;
        dir = fix.travelAngle;
        stamp = ct;
        
        if(ct >= NextGPS_){
            GPSFix& fix = gpsparser_->GetFix();
            
            //write file
            if(coord_file_.size() && (fix.trackingSatellites > 2)){
                std::ofstream f(coord_file_);
                f << "{\n";
                f << "  \"time\": \"" << fix.timestamp.toString() << "\",\n";
                f << "  \"lat\": " << std::setprecision(9) << fix.latitude << ",\n";
                f << "  \"lon\": " << std::setprecision(9) << fix.longitude << "\n";
                f << "}";
                f.close();
            }
            
            NextGPS_ = ct + GPSInterim_;
        }
    }

public:
    //interface to other classes:
    gps(){
#ifdef __OPENWRT__
        //get config
        uci u("ezemon.gps");
#else
        //centos - throw exception 
        
#endif // __OPENWRT__
        
        gps_disable = YesNo(u.GetString("disable", "yes"));
        if(!gps_disable) {
           serops_.device = u.GetString("dev", "/dev/ttyUSB0");
           serops_.baudRate = u.GetInt("baudrate", 9600);
           serops_.bufSize = u.GetInt("bufsize", 64);
        }
        gpsops_.mask = u.GetString("mask", "GGA");
        gpsops_.handler = [this](GPSFix& fix){ fixhandler_(fix); };
     
        GPSInterim_ = u.GetInt("GPSInterim", 3);
        coord_file_ = u.GetString("Coordinates", "");
        fix_file_ = u.GetString("FixReport", "");
     
        if(!gps_disable) {
           //init gps
           gpsdev_ = std::make_shared<serial>(serops_);
           gpsparser_ = std::make_shared<NMEAParser>(gpsops_);
        }
        NextGPS_ = 0;
     
        string tmp = u.GetString("FakeGPS", "no");
        fake_ = YesNo(tmp);
     
        lat = lon = alt = speed = dir = 0;
        stamp = 0;
    }
    
    ezeres poll(){
        if(!gps_disable) {
            try{
                if(!gpsdev_)
                    gpsdev_ = std::make_shared<serial>(serops_);
                if(!gpsparser_)
                    gpsparser_ = std::make_shared<NMEAParser>(gpsops_);
                
                string data = gpsdev_->read(); //Read has to throw if dev is not operational
                
                if(fake_){
                    data  = "$GPVTG,273.7,T,272.4,M,0.7,N,1.3,K,A*24\r\n";
                    data += "$GPRMC,000059.00,A,2504.233108,N,05508.624596,E,0.7,273.7,150419,1.2,E,A*3E\r\n";
                    data += "$GPGSA,A,2,01,10,11,18,23,26,31,32,,,,,1.3,1.1,0.8*36\r\n";
                    data += "$GPGSV,4,1,15,01,56,288,32,03,31,322,16,10,09,108,22,11,40,248,35*71\r\n";
                    data += "$GPGSV,4,2,15,14,32,036,17,16,04,161,17,18,62,222,19,22,51,337,15*7F\r\n";
                    data += "$GPGSV,4,3,15,23,22,267,31,26,16,133,18,31,55,059,17,32,19,047,26*77\r\n";
                    data += "$GPGSV,4,4,15,08,06,210,,46,,,34,49,,,34*4F\r\n";
                    data += "$GPGGA,000100.00,2504.235041,N,05508.625884,E,1,08,1.2,162.0,M,-26.0,M,,*45\r\n";
                    data += "$GNGNS,000100.00,2504.235041,N,05508.625884,E,AAN,09,1.2,162.0,-26.0,,*3E\r\n";
                }

                gpsparser_->AddString(data);
                return EZE_OK;
            }catch(...){
                ERROR << "read from serial failed";
                gpsdev_.reset();
                gpsparser_.reset();
                return -EZE_EIOFAIL;
            }
        }
    }
    
    //--------------------------------------------------------------------------
    //getting data
    
    json_object * GetFix()
    {    
        json_object *fx  = json_object_new_object(),
                    *sat = json_object_new_array();
        
        if(!gps_disable) { 

            GPSFix& fix = gpsparser_->GetFix();
            
            //put fix info - satellites, etc
            for (size_t i = 0; i < fix.almanac.satellites.size(); i++){
                json_object *itm = json_object_new_object();
                json_object_object_add(itm, "snr", json_object_new_double(fix.almanac.satellites[i].snr));
                json_object_object_add(itm, "prn", json_object_new_int(fix.almanac.satellites[i].prn));
                json_object_object_add(itm, "elevation", json_object_new_double(fix.almanac.satellites[i].elevation));
                json_object_object_add(itm, "azimuth", json_object_new_double(fix.almanac.satellites[i].azimuth));
                json_object_array_add(sat, itm);
            }

            json_object_object_add(fx, "tracking", json_object_new_int(fix.trackingSatellites));
            json_object_object_add(fx, "visible", json_object_new_int(fix.visibleSatellites));
            json_object_object_add(fx, "stamp", json_object_new_string(fix.timestamp.toString().c_str()));
            json_object_object_add(fx, "status", json_object_new_int(fix.status));
            json_object_object_add(fx, "quality", json_object_new_int(fix.quality));
            json_object_object_add(fx, "h_accuracy", json_object_new_double(fix.horizontalAccuracy()));
            json_object_object_add(fx, "v_accuracy", json_object_new_double(fix.verticalAccuracy()));
            json_object_object_add(fx, "altitude", json_object_new_double(fix.altitude));
            json_object_object_add(fx, "speed", json_object_new_double(fix.speed));
            json_object_object_add(fx, "direction", json_object_new_double(fix.travelAngle));
            json_object_object_add(fx, "satellites", sat);
            
            if(fix_file_.size()){
                std::ofstream f(fix_file_);
                f << json_object_to_json_string(fx);
                f.close();
            }
       }
        //*MEM_LEAK FIX*/
       //json_object_put(fx);
       //json_object_put(sat);
       return fx;
    }
};
