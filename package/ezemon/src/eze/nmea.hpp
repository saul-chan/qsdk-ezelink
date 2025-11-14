/*
 * NMEAParser.h
 *
 *  Created on: Aug 12, 2014
 *      Author: Cameron Karlsson
 *
 *  See the license file included with this source.
 */

#pragma once

#include "types.h"
#include <cmath>          //trunc

#include <sstream>
#include <vector>
#include <array>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <functional>

//read class definition for info
#define NMEA_PARSER_MAX_BUFFER_SIZE 2000
#define MAX_PARAMS 20
#define _tiny_

using std::array;
using std::vector;
using std::stringstream;
using std::setw;
using std::setfill;
using std::endl;

// =========================== GPS SATELLITE =====================================
class GPSSatellite {
public:
    GPSSatellite() :
        snr(0),
        prn(0),
        elevation(0),
        azimuth(0)
    {};

    //satellite data
    double snr;         // 0-99 dB
    uint32_t prn;       // id - 0-32
    double elevation;   // 0-90 deg
    double azimuth;     // 0-359 deg
    
#ifndef _tiny_
    string toString(){
        stringstream ss;
        ss << "[PRN: " << setw(3) << setfill(' ') << prn << " "
            << "  SNR: " << setw(3) << setfill(' ') << snr << " dB  "
            << "  Azimuth: " << setw(3) << setfill(' ') << azimuth << " deg "
            << "  Elevation: " << setw(3) << setfill(' ') << elevation << " deg  "
            << "]";
        return ss.str();
    };
    operator string(){ return toString(); };
#endif //_tiny_
};

// =========================== GPS ALMANAC =====================================
class GPSAlmanac {
public:
    uint32_t visibleSize;
    uint32_t lastPage;
    uint32_t totalPages;
    uint32_t processedPages;
    void clear(){
        lastPage = 0;
        totalPages = 0;
        processedPages = 0;
        visibleSize = 0;
        satellites.clear();
    };
    void updateSatellite(GPSSatellite sat){
        if (satellites.size() > visibleSize){//we missed the new almanac start page, start over.
            clear();
        }
        satellites.push_back(sat);
    };
    GPSAlmanac() :
        lastPage(0),
        totalPages(0),
        processedPages(0)
    {};

    //mapped by prn
    vector<GPSSatellite> satellites;
#ifndef _tiny_
    double averageSNR(){
        double avg = 0;
        u32 relevant = 0;
        for (size_t i = 0; i < satellites.size(); i++){
            if (satellites[i].snr > 0){
                relevant++;
                avg += satellites[i].snr;
            }
        }
        return avg / (relevant + 1e-9);
    };
    double minSNR(){
        int min = 100;
        if (satellites.size() == 0){
            return 0;
        }
        for (size_t i = 0; i < satellites.size(); i++){
            if ((satellites[i].snr > 0)&&(satellites[i].snr < min)){
                min = satellites[i].snr;
            }
        }
        if (min > 99){
            return 0;
        }
        return min;
    };
    double maxSNR(){
        int max = 0;
        if (satellites.size() == 0){
            return 0;
        }
        for (size_t i = 0; i < satellites.size(); i++){
            if (satellites[i].snr > max){
                max = satellites[i].snr;
            }
        }
        return max;
    };
    double percentComplete(){
        if (totalPages == 0){
            return 0.0;
        }
        return ((double)processedPages) / ((double)totalPages) * 100.0;
    };
#endif //_tiny_
};

// =========================== GPS TIMESTAMP =====================================

// UTC time
class GPSTimestamp {
private:
    std::string monthName(uint32_t index){
        if (index < 1 || index > 12){
            return "???";
        }
        std::string names[] = {
            "January",
            "February",
            "March",
            "April",
            "May",
            "June",
            "July",
            "August",
            "September",
            "October",
            "November",
            "December"
        };
        return names[index - 1];
    };
public:
    GPSTimestamp(){
        hour = 0;
        min = 0;
        sec = 0;

        month = 1;
        day = 1;
        year = 1970;

        rawTime = 0;
        rawDate = 0;
    };

    int32_t hour;
    int32_t min;
    double sec;

    int32_t month;
    int32_t day;
    int32_t year;

    // Values collected directly from the GPS
    double rawTime;
    int32_t rawDate;

    time_t getTime(){
        struct tm t = { 0 };
        t.tm_year = year - 1900;    // This is year-1900, so 112 = 2012
        t.tm_mon = month;           // month from 0:Jan
        t.tm_mday = day;
        t.tm_hour = hour;
        t.tm_min = min;
        t.tm_sec = (int)sec;
        return mktime(&t);
    };

    // Set directly from the NMEA time stamp
    // hhmmss.sss
    void setTime(double raw_ts){
        rawTime = raw_ts;

        hour = (int32_t)trunc(raw_ts / 10000.0);
        min = (int32_t)trunc((raw_ts - hour * 10000) / 100.0);
        sec = raw_ts - min * 100 - hour * 10000;
    };

    // Set directly from the NMEA date stamp
    // ddmmyy
    void setDate(int32_t raw_date){
        rawDate = raw_date;
        // If uninitialized, use posix time.
        if(rawDate == 0) {
            month = 1;
            day = 1;
            year = 1970;
        }
        else {
            day = (int32_t)trunc(raw_date / 10000.0);
            month = (int32_t)trunc((raw_date - 10000 * day) / 100.0);
            year = raw_date - 10000 * day - 100 * month + 2000;
        }
    };

    string toString(){
        std::stringstream ss;
        ss << hour << "h:" << min << "m:" << sec << "s:" << monthName(month) << ":" << day << ":" << year;
        return ss.str();
    };
};

// =========================== GPS FIX =====================================
class GPSFix {
public:
    GPSFix(){
        quality = 0;                // Searching...
        status = 'V';               // Void
        type = 1;                   // 1=none, 2=2d, 3=3d
        dilution = 0;
        horizontalDilution = 0;     // Horizontal - Best is 1, >20 is terrible, so 0 means uninitialized
        verticalDilution = 0;
        latitude = 0;
        longitude = 0;
        speed = 0;
        travelAngle = 0;
        altitude = 0;
        trackingSatellites = 0;
        visibleSatellites = 0;
    };

    GPSAlmanac almanac;
    GPSAlmanac _almanac;
    GPSTimestamp timestamp;

    char status;        // Status: A=active, V=void (not locked)
    uint8_t type;       // Type: 1=none, 2=2d, 3=3d
    uint8_t quality;    // Quality: 
                        //    0 = invalid
                        //    1 = GPS fix (SPS)
                        //    2 = DGPS fix
                        //    3 = PPS fix
                        //    4 = Real Time Kinematic (RTK)
                        //    5 = Float RTK
                        //    6 = estimated (dead reckoning) (2.3 feature)

    double dilution;                    // Combination of Vertical & Horizontal
    double horizontalDilution;          // Horizontal dilution of precision, initialized to 100, best =1, worst = >20
    double verticalDilution;            // Vertical is less accurate

    double altitude;        // meters
    double latitude;        // degrees N
    double longitude;       // degrees E
    double speed;           // km/h
    double travelAngle;     // degrees true north (0-360)
    int32_t trackingSatellites;
    int32_t visibleSatellites;

    double horizontalAccuracy(){
        // horizontal 2drms 95% = 4.0  -- from GPS CHIP datasheets
        return 4.0 * horizontalDilution;
    };
    double verticalAccuracy(){
        // Vertical 2drms 95% = 6.0  -- from GPS CHIP datasheets
        return 6.0 * verticalDilution;
    };
    bool hasEstimate(){
        return (latitude != 0 && longitude != 0) || (quality == 6);
    };
    
    double timeSinceLastUpdate(){ // Returns seconds difference from last timestamp and right now.
        time_t now = time(NULL);
        struct tm stamp = { 0 };

        stamp.tm_hour = timestamp.hour;
        stamp.tm_min = timestamp.min;
        stamp.tm_sec = (int)timestamp.sec;
        stamp.tm_year = timestamp.year-1900;
        stamp.tm_mon = timestamp.month-1;
        stamp.tm_mday = timestamp.day;

        time_t then = mktime(&stamp);
        return difftime(now,then);
    };
#ifndef _tiny_
    static string travelAngleToCompassDirection(double deg, bool abbrev = false){
        //normalize, just in case
        int32_t c = (int32_t)round(deg / 360.0 * 8.0);
        int32_t r = c % 8;
        if (r < 0){
            r = 8 + r;
        }

        if (abbrev){
            std::string dirs[] = {
                "N",
                "NE",
                "E",
                "SE",
                "S",
                "SW",
                "W",
                "NW",
                "N"
            };
            return dirs[r];
        } else {
            std::string dirs[] = {
                "North",
                "North East",
                "East",
                "South East",
                "South",
                "South West",
                "West",
                "North West",
                "North"
            };
            return dirs[r];
        }
    };
    
    string StatusToString(char status){
        switch (status){
        case 'A':
            return "Active";
        case 'V':
            return "Void";
        default:
            return "Unknown";
        }
    };
    
    string TypeToString(uint8_t type){
        switch (type){
        case 1:
            return "None";
        case 2:
            return "2D";
        case 3:
            return "3D";
        default:
            return "Unknown";
        }
    };
    
    string QualityToString(uint8_t quality){
        switch (quality){
        case 0:
            return "Invalid";
        case 1:
            return "Standard";
        case 2:
            return "DGPS";
        case 3:
            return "PPS fix";
        case 4:
            return "Real Time Kinetic";
        case 5:
            return "Real Time Kinetic (float)";
        case 6:
            return "Estimate";
        default:
            return "Unknown";
        }
    };
    
    string toString(){
        stringstream ss;
        std::ios_base::fmtflags oldflags = ss.flags();

        ss  << "========================== GPS FIX ================================" << endl
            << " Satellites: \t\t" << trackingSatellites << " (tracking) of " << visibleSatellites << " (visible)" << endl
            << " < Fix Details >" << endl
            << "   Age:                " << timeSinceLastUpdate() << " s" << endl
            << "   Timestamp:          " << timestamp.toString() << "   UTC   \n\t\t\t(raw: " << timestamp.rawTime << " time, " << timestamp.rawDate << " date)" << endl
            << "   Raw Status:         " << status          << "  (" << StatusToString(status) << ")" << endl
            << "   Type:               " << (int)type       << "  (" << TypeToString(type) << ")" << endl
            << "   Quality:            " << (int)quality    << "  (" << QualityToString(quality) << ")" << endl
            << "   Lat/Lon (N,E):      " << std::setprecision(6) << std::fixed << latitude << "' N, " << longitude << "' E" <<  endl;

        ss.flags(oldflags);  //reset

        ss  << "   DOP (P,H,V):        " << dilution << ",   " << horizontalDilution << ",   " << verticalDilution << endl
            << "   Accuracy(H,V):      " << horizontalAccuracy() << " m,   " << verticalAccuracy() << " m" << endl;

        ss  << "   Altitude:           " << altitude << " m" << endl
            << "   Speed:              " << speed << " km/h" << endl
            << "   Travel Dir:         " << travelAngle << " deg  [" << travelAngleToCompassDirection(travelAngle) << "]" << endl
            << "   SNR:                avg: " << almanac.averageSNR() << " dB   [min: " << almanac.minSNR() << " dB,  max:" << almanac.maxSNR() << " dB]" << endl;

        ss  << " < Almanac (" << almanac.percentComplete() << "%) >" << endl;
        if (almanac.satellites.size() == 0){
            ss << " > No satellite info in almanac." << endl;
        }
        for (size_t i = 0; i < almanac.satellites.size(); i++){
            ss << "   [" << setw(2) << setfill(' ') <<  (i + 1) << "]   " << almanac.satellites[i].toString() << endl;
        }

        return ss.str();
    };
    operator string(){ return toString(); };
#endif //_tiny_
};

// =========================== NMEA Parser =====================================
class NMEAParser {
public:
    
    class MonException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "monitor";
        }
    };
    
    enum NMEAEvents{
        GGA = 0x0001,
        GSA = 0x0002,
        GSV = 0x0004,
        RMC = 0x0008,
        VTG = 0x0010,
        ZDA = 0x0020
    };
    
    typedef std::function<void (GPSFix& fix)> eventhandler;
    
    struct options{
        string mask;
        eventhandler handler;
    };
    
private:
    string buf;
    u32 EventMask;
    u32 event;
    eventhandler handler;
    
    double convertLatLongToDeg(string llstr, string dir){
        double pd = stod(llstr);
        double deg = trunc(pd / 100);               //get ddd from dddmm.mmmm
        double mins = pd - deg * 100;

        deg = deg + mins / 60.0;

        char hdg = 'x';
        if (dir.size() > 0){
            hdg = dir[0];
        }

        //everything should be N/E, so flip S,W
        if (hdg == 'S' || hdg == 'W'){
            deg *= -1.0;
        }

        return deg;
    }

    double convertKnotsToKilometersPerHour(double knots){
        return knots * 1.852;
    }

    u8 calculateChecksum(string &s){
        u8 checksum = 0;
        for (size_t i = 0; i < s.size(); i++){
            checksum = checksum ^ (u8) s[i];
        }
        return checksum;
    };

    bool ProcessSentence(string name, array<string,MAX_PARAMS> &params, u8 nparams){
        
        try{
            if(!name.compare("GPGGA")){
                event = GGA;
                return ParseGGA(params, nparams); //time,position,fix data
            }else if(!name.compare("GPGSA")){
                event = GSA;
                return ParseGSA(params, nparams); //gps receiver operating mode, satellites used in position and DOP values 
            }else if(!name.compare("GPGSV")){
                event = GSV;
                return ParseGSV(params, nparams); //number of gps satellites in view, satellite ID, elevation,azimuth, and SNR 
            }else if(!name.compare("GPRMC")){
                event = RMC;
                return ParseRMC(params, nparams); //time,date, position,course, and speed data 
            }else if(!name.compare("GPVTG")){
                event = VTG;
                return ParseVTG(params, nparams); //course and speed information relative to the ground 
            }else if(!name.compare("GPZDA")){
                event = ZDA;
                return ParseZDA(params, nparams); //1pps timing message
            }else{
                //WARN << "unknown sentence type";
                return false;
            }
        }catch(...){
            return false;
        }
        
        return true;
    };
    
    bool ParseGGA(array<string,MAX_PARAMS> &params, u8 nparams){
        /* -- EXAMPLE --
        $GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47

        $GPGGA,205630.945,3346.1070,N,08423.6687,W,0,03,,30.8,M,-30.8,M,,0000*73        // ATLANTA!!!!

        Where:
        GGA          Global Positioning System Fix Data
        index:
        [0] 123519       Fix taken at 12:35:19 UTC
        [1-2] 4807.038,N   Latitude 48 deg 07.038' N
        [3-4] 1131.000,E  Longitude 11 deg 31.000' E
        [5] 1            Fix quality: 0 = invalid
        1 = GPS fix (SPS)
        2 = DGPS fix
        3 = PPS fix
        4 = Real Time Kinematic
        5 = Float RTK
        6 = estimated (dead reckoning) (2.3 feature)
        7 = Manual input mode
        8 = Simulation mode
        [6] 08           Number of satellites being tracked
        [7] 0.9          Horizontal dilution of position
        [8-9] 545.4,M      Altitude, Meters, above mean sea level
        [10-11] 46.9,M       Height of geoid (mean sea level) above WGS84
        ellipsoid
        [12] (empty field) time in seconds since last DGPS update
        [13] (empty field) DGPS station ID number
        [13]  *47          the checksum data, always begins with *
        */
        
        if (nparams < 13){
            return false;
        }
        
        // TIMESTAMP
        fix.timestamp.setTime(stod(params[0]));
        
        string sll;
        string dir;
        
        // LAT
        fix.latitude = convertLatLongToDeg(params[1], params[2]);
        // LONG
        fix.longitude = convertLatLongToDeg(params[3], params[4]);

        // FIX QUALITY
        fix.quality = (uint8_t)stol(params[5]);

        // TRACKING SATELLITES
        fix.trackingSatellites = (int32_t)stol(params[6]);
        if (fix.visibleSatellites < fix.trackingSatellites){
            fix.visibleSatellites = fix.trackingSatellites;// the visible count is in another sentence.
        }

        // ALTITUDE
        fix.altitude = stod(params[8]);
        return true;
    };
    
    bool ParseGSA(array<string,MAX_PARAMS> &params, u8 nparams){
        /*  -- EXAMPLE --
        $GPGSA,A,3,04,05,,09,12,,,24,,,,,2.5,1.3,2.1*39

        $GPGSA,A,3,18,21,22,14,27,19,,,,,,,4.4,2.7,3.4*32

        Where:
        GSA      Satellite status
        [0] A        Auto selection of 2D or 3D fix (M = manual)
        [1] 3        3D fix - values include: 1 = no fix
        2 = 2D fix
        3 = 3D fix
        [2-13] 04,05... PRNs of satellites used for fix (space for 12)
        [14] 2.5      PDOP (dilution of precision)
        [15] 1.3      Horizontal dilution of precision (HDOP)
        [16] 2.1      Vertical dilution of precision (VDOP)
        [17] *39      the checksum data, always begins with *
        */

        if (nparams < 16){
            return false;
        }

        // FIX TYPE
        fix.type = (int8_t)stol(params[1]);
        
        // DILUTION OF PRECISION  -- PDOP
        double dop = stod(params[14]);
        fix.dilution = dop;

        // HORIZONTAL DILUTION OF PRECISION -- HDOP
        double hdop = stod(params[15]);
        fix.horizontalDilution = hdop;

        // VERTICAL DILUTION OF PRECISION -- VDOP
        double vdop = stod(params[16]);
        fix.verticalDilution = vdop;
        
        return true;
    };
    
    bool ParseGSV(array<string,MAX_PARAMS> &params, u8 nparams){
        /*  -- EXAMPLE --
        $GPGSV,2,1,08,01,40,083,46,02,17,308,41,12,07,344,39,14,22,228,45*75
        $GPGSV,3,1,12,01,00,000,,02,00,000,,03,00,000,,04,00,000,*7C
        $GPGSV,3,2,12,05,00,000,,06,00,000,,07,00,000,,08,00,000,*77
        $GPGSV,3,3,12,09,00,000,,10,00,000,,11,00,000,,12,00,000,*71

        Where:
        GSV          Satellites in view
        [0] 2            Number of sentences for full data
        [1] 1            sentence 1 of 2
        [2] 08           Number of satellites in view

        [3] 01           Satellite PRN number
        [4] 40           Elevation, degrees
        [5] 083          Azimuth, degrees
        [6] 46           SNR - higher is better
        [...]   for up to 4 satellites per sentence
        [17] *75          the checksum data, always begins with *
        */ 
        if (nparams < 6){
            return false;
        }

        // VISIBLE SATELLITES
        fix.visibleSatellites = (int32_t)stol(params[2]);
        if (fix.trackingSatellites == 0){
            fix.visibleSatellites = 0; // if no satellites are tracking, then none are visible!
        }// Also NMEA defaults to 12 visible when chip powers on. Obviously not right.
        
        //return if there's no satelites
        if (fix.visibleSatellites == 0){
            fix.almanac.clear();
        }
        
        uint32_t totalPages = (uint32_t)stol(params[0]);
        uint32_t currentPage = (uint32_t)stol(params[1]);

        //if this is the first page, then reset the almanac
        if (currentPage == 1){
            fix._almanac.clear();
        }

        fix._almanac.lastPage = currentPage;
        fix._almanac.totalPages = totalPages;
        fix._almanac.visibleSize = fix.visibleSatellites;

        int entriesInPage = (params.size() - 3) >> 2;   //first 3 are not satellite info
        //- entries come in 4-ples, and truncate, so used shift
        GPSSatellite sat;
        for (int i = 0; i < entriesInPage; i++){
            int prop = 3 + i * 4;
            // PRN, ELEVATION, AZIMUTH, SNR
            if( (params[prop  ].size() < 1) || (params[prop+1].size() < 1) ||
                (params[prop+2].size() < 1) || (params[prop+3].size() < 1) )
                continue;
            sat.prn = (uint32_t)stol(params[prop]);
            sat.elevation = (uint32_t)stol(params[prop + 1]);
            sat.azimuth = (uint32_t)stol(params[prop + 2]);
            sat.snr = (uint32_t)stol(params[prop + 3]);

            //cout << "ADDING SATELLITE ::" << sat.toString() << endl;
            fix._almanac.updateSatellite(sat);
        }

        fix._almanac.processedPages++;

        if (currentPage == totalPages){
            fix.almanac = fix._almanac;
        }

        return true;
    };
    
    bool ParseRMC(array<string,MAX_PARAMS> &params, u8 nparams){
        /*  -- EXAMPLE ---
        $GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A
        $GPRMC,235957.025,V,,,,,,,070810,,,N*4B
        $GPRMC,061425.000,A,3346.2243,N,08423.4706,W,0.45,18.77,060914,,,A*47

        Where:
        RMC          Recommended Minimum sentence C
        [0] 123519       Fix taken at 12:35:19 UTC
        [1] A            Status A=active or V=Void.
        [2-3] 4807.038,N   Latitude 48 deg 07.038' N
        [4-5] 01131.000,E  Longitude 11 deg 31.000' E
        [6] 022.4        Speed over the ground in knots
        [7] 084.4        Track angle in degrees True
        [8] 230394       Date - 23rd of March 1994
        [9-10] 003.1,W      Magnetic Variation
        [10] *6A          The checksum data, always begins with *
        // NMEA 2.3 includes another field after
        */
        
        if (nparams < 9){
            return false;
        }
        
        // TIMESTAMP
        fix.timestamp.setTime(stod(params[0]));

        // LAT
        fix.latitude = convertLatLongToDeg(params[2], params[3]);

        // LONG
        fix.longitude = convertLatLongToDeg(params[4], params[5]);

        // ACTIVE
        char status = 'V';
        if (params[1].size() > 0){
            status = params[1][0];
        }
        fix.status = status;

        fix.speed = convertKnotsToKilometersPerHour(stod(params[6]));// received as knots, convert to km/h
        if(params[7].size() > 0) fix.travelAngle = stod(params[7]);
        fix.timestamp.setDate((int32_t)stol(params[8]));
        return true;
    };
    
    bool ParseVTG(array<string,MAX_PARAMS> &params, u8 nparams){
        /*
        $GPVTG,054.7,T,034.4,M,005.5,N,010.2,K*48

        where:
        VTG          Track made good and ground speed
        [0-1]   054.7,T      True track made good (degrees)
        [2-3]   034.4,M      Magnetic track made good
        [4-5]   005.5,N      Ground speed, knots
        [6-7]   010.2,K      Ground speed, Kilometers per hour
        [7] *48          Checksum
        */
        if (nparams < 8){
            return false;
        }
        // SPEED
        // if empty, is converted to 0
        fix.speed = stod(params[6]);        //km/h
        return true;
    };
    
    bool ParseZDA(array<string,MAX_PARAMS> &params, u8 nparams){
        
        return true;
    };
protected:
    GPSFix fix;

public:
    
    NMEAParser(options& ops){
        handler = ops.handler;
        EventMask = 0;
        if(ops.mask.find("GGA") != string::npos)
            EventMask |= GGA;
        if(ops.mask.find("GSA") != string::npos)
            EventMask |= GSA;
        if(ops.mask.find("GSV") != string::npos)
            EventMask |= GSV;
        if(ops.mask.find("RMC") != string::npos)
            EventMask |= RMC;
        if(ops.mask.find("VTG") != string::npos)
            EventMask |= VTG;
        if(ops.mask.find("ZDA") != string::npos)
            EventMask |= ZDA;
    };
    //~NMEAParser();

    // Byte streaming functions
    void AddString(string &data){
        stringstream ss(buf + data);
        string line;
        bool supposed_end = false;
        
        while(getline(ss,line,'\n')){
            if(line[line.size()-1] != '\r'){
                buf = line;
                supposed_end = true;
            }else{
                if(supposed_end){
                    ERROR << "lines are not ending properly";
                    buf.clear();
                    return;
                }
                readSentence(line);
            }
        }
    };
    
    // This function expects the data to be a single line with an actual sentence in it, else it throws an error.
    void readSentence(string &cmd){
        //DEBUG << "Processing NEW sentence...";
        
        if (cmd.size() == 0){
            WARN << "Sentence is blank";
            return;
        }
        
        if(cmd[0] != '$'){
            WARN << "Sentence doesn't start with dollar";
            return;
        }
        
        // Remove all whitespace characters.
        //squish(cmd);
        
        //DEBUG << "NMEA string: "<< cmd;
        
        // Seperates the data now that everything is formatted
        array<string,MAX_PARAMS> params;
        
        string name;
        stringstream ss(cmd);
        u8 nparams = 0;
        
        if(!getline(ss,name,',')){
            ERROR << "No params in the sentence";
            return;
        }
        
        //exclude $
        name = name.substr(1);
        
        while(getline(ss,params[nparams],',')){
            nparams++;
            if(nparams>MAX_PARAMS-1){
                ERROR << "Too many params in the sentence";
                return;
            }
        }
        
        //last param includes checksum
        string lastparam = params[nparams-1];
        size_t cpos = lastparam.find('*'); //position of the checksum
        
        if(cpos == string::npos){ //if checksum is not present
            WARN << "checksum is not present";
        }else{
            u8 chsum;
            try{
                chsum = stol(lastparam.substr(++cpos),nullptr,16);
            }catch(...){
                ERROR << "checksum is not integer:";
                return;
            }
            
            //save last param without checksum
            params[nparams-1] = lastparam.substr(0,cpos-1); // '*' must not be included
            
            //calculate checksum
            cpos = cmd.find('*');
            if(cpos == string::npos){ //if checksum is not present
                ERROR << "what?? i knew it's not a paranoia";
                exit(1);
            }
            string chkstr = cmd.substr(1,cpos-1);
            
            if(chsum != calculateChecksum(chkstr)){
                WARN << "checksum is not valid";
                return;
            }
        }
        
        if(ProcessSentence(name, params, nparams) && (EventMask & event) && handler){
            handler(fix);
        }
    };
    
    GPSFix& GetFix(){ return fix;};
};
