/* 
 * monitor tools for centos server/openwrt with json output
 * Author: Alex Ivanov
 *
 * Created on Luly 2, 2018, 13:21
 */

/*
TODO:
*/
 

//for startup time
#include <unistd.h>
#include <linux/unistd.h>       /* for _syscallX macros/related stuff */
//#include <linux/kernel.h>       /* for struct sysinfo */ //in new openwrt it's not required
#include <sys/sysinfo.h>

//string splitter
#include <sstream>
#include <iostream>

//fstream
#include <fstream>
#include "uci.hpp"

//json-c
#include <json-c/json.h>

//functional
#include <functional>

#include <memory>

#ifdef __GPS__
#include "gps.hpp"
#endif //GPS
using std::fstream;

//using std::;
using std::shared_ptr;

extern u8 gps_enable; 
//------------------------------------------------------------------------------
//globals, signals
//------------------------------------------------------------------------------

class monitor{
public:
    class MonException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "monitor";
        }
    };
    
    //get/set usage from store
    typedef std::function<void (string const & intrf, u64& in, u64& out)> usagegetter;
    typedef std::function<void (string const & intrf, u64 const & in, u64 const & out)> usagesetter;
    
private:
    //options
    string& mac_;
	string& id_;
	string& capab_;
    
    //--------------------------------------------------------------------------
    //utils
    //--------------------------------------------------------------------------
    u32 GetIntVal_(stringstream &ss, char delim=','){
        string tmp;
        getline(ss, tmp, delim);
        u32 val;
        //DEBUG << "converting " << tmp << " to int";
        try{
            val= stoul(tmp);
        }
        catch(...){
            throw MonException(string( "wrong parameter: " ) + tmp);
        }
        return val;
    }
    
    //Get timestamp in time zone Z
    void TimeStamp(json_object *res){
        time_t tstamp = time(NULL);
        json_object_object_add(res, "timestamp", json_object_new_int64(tstamp));
    }
    
    //--------------------------------------------------------------------------
    //system monitoring
    //--------------------------------------------------------------------------
    vector<string> fs_;
    
    //Get uptime info
    void UpTimeInfo(json_object *res){
        string outp = ExecCmd("cat /proc/uptime");
        
        size_t rxb = outp.find(".");
        if(rxb == string::npos){
            throw MonException( "improper output of uptime" );
        }
        
        json_object_object_add(res, "uptime", json_object_new_string(outp.substr(0,rxb).c_str()));
    };
    
    //Get cpu and memory
    void CPUMemInfo(json_object * res){
        string outp = ExecCmd("top -b -n1 | head -2");
        
        //seach for mem info
        size_t pos = outp.find("Mem:");
        if(pos == string::npos){
            throw MonException( "can't find memory info" );
        }
        
        //json_object *res = json_object_new_object();
        json_object *memres = json_object_new_object();
        
        string subs = outp.substr(pos);
        stringstream ss(subs);
        string tmp; getline(ss, tmp, ' '); //this should be "Mem:"
        
        //DEBUG << "memory: " << subs;
#ifndef __OPENWRT__
        u32 memtot  = GetIntVal_(ss); //this should be used memory
        u32 memused = GetIntVal_(ss); //this should be free memory
        u32 memfree = GetIntVal_(ss); //this should be shared memory
        u32 membuff = GetIntVal_(ss); //this should be buff memory
        u32 memcach = 0;//GetIntVal_(ss); //this should be cached memory
#else
        u32 memused = GetIntVal_(ss); //this should be used memory
        u32 memfree = GetIntVal_(ss); //this should be free memory
        /*u32 memshrd = */GetIntVal_(ss); //this should be shared memory
        u32 membuff = GetIntVal_(ss); //this should be buff memory
        u32 memcach = GetIntVal_(ss); //this should be cached mem
        u32 memtot  = memfree+memused;/*+memshrd+membuff+memcach;*/
#endif //__OPENWRT__
        json_object_object_add(memres, "UsedMemory", json_object_new_int64(100*memused/memtot));
        json_object_object_add(memres, "MemFree", json_object_new_int64(memfree));
        json_object_object_add(memres, "Buffers", json_object_new_int64(membuff));
        json_object_object_add(memres, "Cached", json_object_new_int64(memcach));
        json_object_object_add(memres, "MemTotal", json_object_new_int64(memtot));
        
        //add to higher level
        json_object_object_add(res, "memInfo", memres);
        
        //now seach for cpu info
#ifndef __OPENWRT__
        pos = outp.find("Cpu(s):");
#else
        pos = outp.find("CPU:");
#endif //__OPENWRT__

        if(pos == string::npos){
            json_object_put(res);
            throw MonException( "can't find cpu info" );
        }
        
        json_object *cpures = json_object_new_object();
        
        stringstream ss1(outp.substr(pos));
        getline(ss1, tmp, ' '); //this should be "CPU:"
        
        //DEBUG << "cpu: " << outp.substr(pos);
        
        u32 cpuusr = GetIntVal_(ss1,'\%'); //usr cpu
        //u32 cpusys = GetIntVal_(ss1,'\%'); //sys cpu
        //u32 cpunic = GetIntVal_(ss1,'\%'); //nic cpu
        //u32 cpuidl = GetIntVal_(ss1,'\%'); //idle cpu
        //u32 cpuwt  = GetIntVal_(ss1,'\%'); //wait cpu
        //u32 cpuhi  = GetIntVal_(ss1,'\%'); //hard irq cpu
        //u32 cpusi  = GetIntVal_(ss1,'\%'); //soft irq cpu
        //u32 cpust  = GetIntVal_(ss1); //st cpu??
        
        json_object_object_add(cpures, "all", json_object_new_int(cpuusr));
        json_object_object_add(res, "cpuInfo", cpures);
    };
    
    //Get disk info
    void FSInfo(json_object *res){
        string outp = ExecCmd("df");
        json_object *arr = json_object_new_array();
        
        for(auto& fs: fs_){
            size_t pos = outp.find(fs);
            if(pos == string::npos){
                throw MonException( "can't find filesystem to report" );
            }
            
            string subs = outp.substr(pos);
            stringstream ss(subs);
            string tmp, blocks, theuse, mpoint;
            getline(ss, tmp, ' '); //this should be the fylesystem
            ss >> std::skipws >> blocks >> tmp >> tmp >> theuse >> mpoint;
            
            json_object* itm = json_object_new_object();
            
            json_object_object_add(itm, "Type", json_object_new_string("ext4"));
            json_object_object_add(itm, "Filesystem", json_object_new_string(fs.c_str()));
            json_object_object_add(itm, "UsedPercentage", json_object_new_string(theuse.c_str()));
            json_object_object_add(itm, "MountedOn", json_object_new_string(mpoint.c_str()));
            json_object_object_add(itm, "Blocks", json_object_new_string(blocks.c_str()));
            
            json_object_array_add(arr, itm);
        }
        
        json_object_object_add(res, "diskInfo", arr);
    };
    
    //Get hotspot info
    void HotSpotInfo(json_object *res){
        string outpp = ExecCmd("chilli_query list | grep pass -c");
        string outpd = ExecCmd("chilli_query list | grep dnat -c");
        
        json_object *itm = json_object_new_object();
        
        json_object_object_add(itm, "PASS", json_object_new_string(outpp.c_str()));
        json_object_object_add(itm, "DNAT", json_object_new_string(outpd.c_str()));
        
        json_object_object_add(res, "hotspotInfo", itm);
    };
    
    
    //--------------------------------------------------------------------------
    //network monitoring
    //--------------------------------------------------------------------------
    
    //bandwidth & usage
    struct usage{
        string intrf;
        u64 TotalIn, TotalOut;
        u64 PrevBytesIn, PrevBytesOut;
        time_t PrevTime;
        u32 BandwUp, BandwDown;
    };
    
    usagegetter getusage_;
    usagesetter setusage_;
    vector<usage> NetStats_;
    u32 UsageSavePeriod_;
    time_t UsageSaveTout_;
    u32 NetAvgTime;
    u16 NetPeriod_, NetCnt_;
    
    //Get bandwidth info
    void NetUsage(string& intrf, u64 &in, u64 &out){
        string outp = ExecCmd("ifconfig " + intrf);
        
        size_t rxb = outp.find("RX bytes:");
        if(rxb == string::npos){
            throw MonException( "can't find rx packets" );
        }
        
        rxb += strlen("RX bytes:");
        
        try{
            in = stoull(outp.substr(rxb));
        }
        catch(...){
            throw MonException( string("wrong in bytes: ") + outp.substr(rxb));
        }
        
        size_t txb = outp.find("TX bytes:");
        if(txb == string::npos){
            throw MonException( "can't find tx packets" );
        }
        
        txb += strlen("TX bytes:");
        
        try{
            out = stoull(outp.substr(txb));
        }
        catch(...){
            throw MonException( string("wrong out bytes: ") + outp.substr(txb));
        }
    };
    
    void NetInfo(json_object *res){
        json_object *arr = json_object_new_array();
        for(auto& usage : NetStats_){
            u64 BytesIn, BytesOut;
            try{
                NetUsage(usage.intrf, BytesIn, BytesOut);
            }catch(EzeException& e){
                ERROR << "net usage exception " << e.what();
                continue;
            }
            if((usage.PrevBytesIn > BytesIn) || (usage.PrevBytesOut > BytesOut)){
                //ERROR("ezemon: detected usage measurement skew, exiting");
                //exit(-1);
                throw MonException("netinfo: detected bandwidth measurement skew");
            }
            
            time_t Time = time(NULL);
            if( (u32)(Time - usage.PrevTime) > NetAvgTime){
                usage.BandwDown = (BytesIn-usage.PrevBytesIn)*8/(Time-usage.PrevTime);
                usage.BandwUp = (BytesOut-usage.PrevBytesOut)*8/(Time-usage.PrevTime);
                
                usage.TotalIn += BytesIn-usage.PrevBytesIn;
                usage.TotalOut += BytesOut-usage.PrevBytesOut;
            
                usage.PrevBytesIn = BytesIn;
                usage.PrevBytesOut = BytesOut;
                usage.PrevTime = Time;
            }
            
            json_object *itm = json_object_new_object();
            json_object_object_add(itm, "down", json_object_new_int(usage.BandwDown));
            json_object_object_add(itm, "up", json_object_new_int(usage.BandwUp));
            json_object_object_add(itm, "downoct", json_object_new_int(usage.TotalIn));
            json_object_object_add(itm, "upoct", json_object_new_int(usage.TotalOut));
            json_object_object_add(itm, "intrf", json_object_new_string(usage.intrf.c_str()));
            
            json_object_array_add(arr, itm);
        }
        
        json_object_object_add(res,"bandWidthInfo",arr);
        
        //execute periodic task
        time_t Time = time(NULL);
        if(Time > UsageSaveTout_){
            UsageSaveTout_ = Time + UsageSavePeriod_;
            for(auto& usage : NetStats_){
                setusage_(usage.intrf, usage.TotalIn, usage.TotalOut);
            }
        }
    };
    
    //--------------------------------------------------------------------------
    //WIRELESS monitoring
    //--------------------------------------------------------------------------
#ifdef __WIRELESS__
    vector<string> wlans_;
/*****/
    void APCtlInfo(json_object *res){
        string outp = ExecCmd("/lib/hook_in.sh");
        json_object_object_add(res, "APCTL", json_object_new_string(outp.c_str()));
    }
    void ScanInfo(json_object *res){
        json_object *arr = json_object_new_array();
        json_object_object_add(res, "SCAN", arr);
    }
    
    void SSIDInfo(json_object *res){
        string resp = ExecCmd("cat /tmp/radiolist");
        json_object *ssidinf = json_tokener_parse(resp.c_str());
        if(ssidinf)
            json_object_object_add(res, "SSIDs", ssidinf);
    }
    
    //Get associated users
    void STAInfo(json_object *res){
        json_object *arr = json_object_new_array();
        
        for(string wlan : wlans_){
            string STAs = ExecCmd(string("/lib/iw dev ") + wlan + " station dump");
            //DEBUG << "stations: " << STAs;
            stringstream ss(STAs);
            string tmp,mac,intrf;
            s8 signal=0; u32 aaa=0;
            u16 txb=0,rxb=0;
            u64 tx=0,rx=0;
            
            //search for "station" entry
            while(getline(ss, tmp)){
                stringstream lns(tmp);
                string tmp1;
                //DEBUG << "station: " << tmp;
                try{
                    getline(lns,mac,',');
                    getline(lns,intrf,',');
                    if((mac.size()==0) || (intrf.size()==0)) continue;
                    //rx,tx
                    getline(lns,tmp1,','); //DEBUG << "station rx: " <<tmp1; rx = stoull(tmp1);
                    getline(lns,tmp1,','); //DEBUG << "station tx: " <<tmp1; tx = stoull(tmp1);
                    //signal
                    getline(lns,tmp1,','); signal = stoi(tmp1);
                    //rxb,txb
                    getline(lns,tmp1,','); rxb = stoul(tmp1);
                    getline(lns,tmp1,','); txb = stoul(tmp1);
                    //flags
                    getline(lns,tmp1,','); aaa = stoul(tmp1);
                }catch(...){
                    ERROR << "iw probably not patched, so STA info is not available";
                    json_object_object_add(res, "STAs", arr);
                    return;
                }
                json_object *itm = json_object_new_object();
                json_object_object_add(itm, "mac", json_object_new_string(mac.c_str()));
                json_object_object_add(itm, "intrf", json_object_new_string(intrf.c_str()));
                json_object_object_add(itm, "signal", json_object_new_int(signal));
                json_object_object_add(itm, "aaa", json_object_new_int(aaa));
                json_object_object_add(itm, "rxb", json_object_new_int(rxb));
                json_object_object_add(itm, "txb", json_object_new_int(txb));
                json_object_object_add(itm, "tx", json_object_new_int64(tx));
                json_object_object_add(itm, "rx", json_object_new_int64(rx));
                json_object_array_add(arr, itm);
            }
        }
        json_object_object_add(res, "STAs", arr);
    };
#endif //__WIRELESS__
    //--------------------------------------------------------------------------
    //GPS monitoring
    //--------------------------------------------------------------------------
#ifdef __GPS__
    shared_ptr<gps> gpsmon;
    void FixInfo_(json_object *res){
        if(!gpsmon)
            return;
        json_object* itm = gpsmon->GetFix();
        if(itm)
            json_object_object_add(res, "FIX", itm);
    }
#endif //__GPS__

#ifdef __4G__
    void CellInfo(json_object* res){
        string resp = ExecCmd("cat /tmp/4ginfo");
        std::cerr << "No 4ginfo file"<<"\n";
        json_object *signinf = json_tokener_parse(resp.c_str());
        if(signinf)
            json_object_object_add(res, "4G", signinf);
    }
#endif  //__4G__
    
public:
    //--------------------------------------------------------------------------
    //interface to other classes
    monitor(string& mac, string& id, string& capab, usagegetter getter, usagesetter setter):
        mac_(mac),
		id_(id),
		capab_(capab),
        getusage_(getter), setusage_(setter)
    {
        //get config
#ifdef __OPENWRT__
        uci u("ezemon.monitor");
#else
        jsoncfg u("/etc/ezemon.json");
#endif
    
        UsageSavePeriod_ = u.GetInt("UsageSavePeriod", 300);    

#ifdef __GPS__
        gpsmon = std::make_shared<gps>();
#endif //__GPS__
        
        fs_ = split(u.GetString("filesystems", "tmpfs"), ',');
        auto intrfs = split(u.GetString("interfaces", "eth0"), ',');
        
        for(auto intrf : intrfs){
            usage usg;
            usg.intrf = intrf;
            getusage_(intrf, usg.TotalIn, usg.TotalOut);
            try{
                NetUsage(intrf, usg.PrevBytesIn, usg.PrevBytesOut);
            }
            catch(EzeException& e){
                ERROR << "wired lan exception " << e.what();
                usg.PrevBytesIn = 0;
                usg.PrevBytesOut = 0;
            }
            NetUsage(intrf, usg.PrevBytesIn, usg.PrevBytesOut);
            usg.PrevTime = time(NULL);
            usg.BandwDown = usg.BandwUp = 0;
            NetStats_.push_back(usg);
        }
    
#ifdef __WIRELESS__
        wlans_ = split(u.GetString("wlans", "wlan0"), ',');
        
        //add also wlans
        for(auto wlan : wlans_){
            usage usg;
            usg.intrf = wlan;
            getusage_(wlan, usg.TotalIn, usg.TotalOut);
            try{
                NetUsage(wlan, usg.PrevBytesIn, usg.PrevBytesOut);
            }
            catch(EzeException& e){
                ERROR << "wlan exception " << e.what();
                usg.PrevBytesIn = 0;
                usg.PrevBytesOut = 0;
            }
            usg.PrevTime = time(NULL);
            usg.BandwDown = usg.BandwUp = 0;
            NetStats_.push_back(usg);
        }
#endif //__WIRELESS__
    }
    
    //not throwing exceptions
    void GetInfo(json_object *res, const char* args){
        TimeStamp(res);
        json_object_object_add(res, "mac", json_object_new_string(mac_.c_str()));
		
	if(strstr(args, "id") != NULL)
		json_object_object_add(res, "id", json_object_new_string(id_.c_str()));
	if(strstr(args, "cap") != NULL)
		json_object_object_add(res, "capab", json_object_new_string(capab_.c_str()));
		
        try{
            UpTimeInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "uptime error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "cpu") != NULL)
        try{
            CPUMemInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "memInfo error", json_object_new_string(ex.what().c_str()));
            json_object_object_add(res, "cpuInfo error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "fs") != NULL)
        try{
            FSInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "fsInfo error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "hs") != NULL)
        try{
            HotSpotInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "hotspotInfo error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "net") != NULL)
        try{
            NetInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "netInfo error", json_object_new_string(ex.what().c_str()));
        }
        
#ifdef __WIRELESS__
        if(strstr(args, "sta") != NULL)
        try{
            STAInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "staInfo error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "ssids") != NULL)
        try{
            SSIDInfo(res);
        }catch(EzeException &ex){
            ERROR << " during SSIDInfo: " << ex.what();
            json_object_object_add(res, "SSIDInfo error", json_object_new_string(ex.what().c_str()));
        }
        
        if(strstr(args, "scan") != NULL)
        try{
            ScanInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "probInfo error", json_object_new_string(ex.what().c_str()));
        }
        if(strstr(args, "ap") != NULL)
        try{
            APCtlInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "APInfo error", json_object_new_string(ex.what().c_str()));
        }
#endif //__WIRELESS__

#ifdef __GPS__
        if(strstr(args, "fix") != NULL)
        try{
            FixInfo_(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "fix error", json_object_new_string(ex.what().c_str()));
        }
#endif  //__GPS__

#ifdef __4G__
        if(strstr(args, "4g") != NULL)
        try{
            CellInfo(res);
        }catch(EzeException &ex){
            ERROR << " during GetInfo: " << ex.what();
            json_object_object_add(res, "4GInfo error", json_object_new_string(ex.what().c_str()));
        }
#endif  //__4G__

    }
    
    //callback for the successful transmission
    //if class has some info which needs to be sent without losses - this func should
    //clear this info
    void TxOK(){
    }
    
    void poll(){
#ifdef __GPS__
        if(gpsmon){
            gpsmon->poll();
        }
#endif //GPS
    }
    
    string& mac() { return mac_; }
    string& id()  { return id_; }
    
#ifdef __GPS__
    double dir(){ return gpsmon ? gpsmon->dir : -1;}
    double lat(){ return gpsmon ? gpsmon->lat : -1; }
    double lon(){ return gpsmon ? gpsmon->lon : -1; }
    double alt(){ return gpsmon ? gpsmon->alt : -1; }
    double speed(){ return gpsmon ? gpsmon->speed : -1; }
    time_t stamp(){ return gpsmon ? gpsmon->stamp : 0; }
#endif
};
