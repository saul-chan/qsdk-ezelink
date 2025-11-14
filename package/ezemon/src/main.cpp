/* 
 * File:   main.cpp
 * Author: Alex Ivanov
 *
 * Created on Luly 2, 2018, 13:21
 */

/*
TODO:
*/
 
#include "json.hpp"
#include <cstdlib>
#include <unistd.h>         //sleep
#include "log.hpp"

#ifdef __OPENWRT__
#include "uci.hpp"          //uci
#else
#include "jsoncfg.hpp"      //config from json file
#endif

#include "url.hpp"          //url of the srv
#include "monitor.hpp"      //monitor
#include "bkgfork.hpp"

#include "encstream.hpp"
using namespace nlohmann;
using  std::cerr;
u8 quitting;
ipaddr ctrl_ip;
u16 ctrl_port;
string keepalive_srv;
json gps_coord;
extern u8 gps_disable;
using std::ifstream;

//Send static GPS from /etc/config/static_gps.json if GPS is disabled
//in /etc/config/ezemon
string AddGPSMsg(monitor& mon,string lat,string lon,string alt,string speed,string dir,string stamp) {

    string msg(256,0);
    msg  = "{\"mac\":\"" + mon.mac() + "\",";
    msg += "\"id\":\"" + mon.id() + "\",";
    msg += "\"content\":\"gps\",";
    msg += "\"lat\":" + lat + ",";
    msg += "\"lon\":" + lon + ",";
    msg += "\"alt\":" + alt + ",";
    msg += "\"speed\":" + speed + ",";
    msg += "\"dir\":" + dir + ",";
    msg += "\"stamp\":" + stamp + "}";
    return msg;

}
void sendgps(EncStream& encs, monitor& mon){
    string msg;
    if(gps_disable){
        string lat,lon,alt,speed_var,dir,stamp_var;
        ifstream GPSStaticFile("/etc/config/static_gps.json");
        if(!GPSStaticFile.is_open()){
                DEBUG<<"can't find config file\n";
                //exit(1);
        }
        GPSStaticFile >> gps_coord;
        lat = gps_coord.value("latitude","0");
        lon = gps_coord.value("longitude","0");
        alt = gps_coord.value("altitude","0");
        speed_var = gps_coord.value("speed","0");
        dir = gps_coord.value("direction","0");
        stamp_var = gps_coord.value("stamp","0");
        msg = AddGPSMsg(mon,lat,lon,alt,speed_var,dir,stamp_var);
        DEBUG << "GPS MODULE DISABLED - GPS SENT";
        encs.Send(msg, ctrl_ip, ctrl_port);
        GPSStaticFile.close();
        fstream fs("/tmp/cntrcomm",fstream::out);
        fs << time(NULL);
        fs.close();
    }
    else{
    	string msg(256,0);
        msg  = "{\"mac\":\"" + mon.mac() + "\",";
        msg += "\"id\":\"" + mon.id() + "\",";
        msg += "\"content\":\"gps\",";
        msg += "\"lat\":" + to_string(mon.lat()) + ",";
        msg += "\"lon\":" + to_string(mon.lon()) + ",";
        msg += "\"alt\":" + to_string(mon.alt()) + ",";
        msg += "\"speed\":" + to_string(mon.speed()) + ",";
        msg += "\"dir\":" + to_string(mon.dir()) + ",";
        msg += "\"stamp\":" + to_string(mon.stamp()) + "}";
        DEBUG << "GPS MODULE ENABLED - GPS SENT";
    	encs.Send(msg, ctrl_ip, ctrl_port);
    	fstream fs("/tmp/cntrcomm",fstream::out);
    	fs << time(NULL);
    	fs.close();
    }
   //encs.Send(msg, ctrl_ip, ctrl_port);
   //fstream fs("/tmp/cntrcomm",fstream::out);
   //fs << time(NULL);
   //fs.close();
}

void keepalive(EncStream& encs, monitor& mon){
    string msg = "{\"mac\":\"" + mon.mac() + "\",";
    msg += "\"id\":\"" + mon.id() + "\"}";
    
    auto srvs = split(keepalive_srv,',');
    
    for(auto& dest : srvs){
        try{
            url _url(dest);
            if(!_url.valid())
                continue;
            auto ips = resolve(_url.host());
            for(auto& ip : ips){
                string _msg = msg; //this will be modified by Send
                INFO << "sending keepalive " << ip;
                encs.Send(_msg, ip, _url.port());
            }
        }catch(...){
            ERROR << "can't interpret keepalive " << dest;
        }
    }
}


string ProcCmd(monitor& mon, EncStream& encs, const char* data, u16 len){
    struct json_tokener *tok = json_tokener_new();
    struct json_object *obj = json_tokener_parse_ex(tok, data, len);
    
    if(!obj)
        return "{\"error\":1}";
    
    json_object *kval;
    const char *cmds = NULL;
    const char *args = NULL;
    
    if(json_object_object_get_ex(obj, "cmd", &kval))
        cmds = json_object_get_string(kval);
    if(json_object_object_get_ex(obj, "arg", &kval))
        args = json_object_get_string(kval);
     
   
 
    if((!cmds)||(!args)){
     	//*MEM_LEAK FIX*/
    	json_tokener_free(tok);
    	json_object_put(obj);    
        return "{\"error\":2}";
    }
    
    DEBUG << "got cmd: " << cmds << ": " << args;
    
    if(!strcmp(cmds, "mon")){
        //send mon info
        DEBUG << "got mon: ";
        json_object *outp = json_object_new_object();
        json_object_object_add(outp, "content", json_object_new_string("mon"));
        //json_object_object_add(outp, "id", json_object_new_string(id.c_str()));
        //json_object_object_add(outp, "mac", json_object_new_string(mac.c_str()));
        //json_object_object_add(outp, "capabilities", json_object_new_string(capab.c_str()));
        mon.GetInfo(outp,args);
        const char* outps = json_object_to_json_string(outp);
        string soutp = outps;
        json_object_put(outp);
     	//*MEM_LEAK FIX*/
    	json_tokener_free(tok);
    	json_object_put(obj);    
        return soutp;
    }
    
    if((!strcmp(cmds, "exec")) || (!strcmp(cmds, "cout"))){
        //send mon info
        DEBUG << "got exec/cout: ";
        fstream fs("/tmp/rpc.sh",fstream::out);
        fs << args;
        fs.close();
        string soutp = ExecCmd("chmod +x /tmp/rpc.sh && /tmp/rpc.sh");
        json_object *outp = json_object_new_object();
        json_object_object_add(outp, "content", json_object_new_string(cmds));
        json_object_object_add(outp, "answ", json_object_new_string(soutp.c_str()));
        soutp = json_object_to_json_string(outp);
        json_object_put(outp);
     	//*MEM_LEAK FIX*/
    	json_tokener_free(tok);
    	json_object_put(obj);    
        return soutp;
    }
    
    if(!strcmp(cmds, "cin")){
        //send mon info
        string soutp = ExecCmd("/bin/hook_in.sh");
        DEBUG << "got exec/cin: ";
        json_object *outp = json_object_new_object();
        json_object_object_add(outp, "content", json_object_new_string("cin"));
        json_object_object_add(outp, "answ", json_object_new_string(soutp.c_str()));
        soutp = json_object_to_json_string(outp);
        json_object_put(outp);
     	//*MEM_LEAK FIX*/
    	json_tokener_free(tok);
    	json_object_put(obj);    
        return soutp;
    }
    
     //*MEM_LEAK FIX*/
    json_tokener_free(tok);
    json_object_put(obj);    
    return "{\"error\":3}";
}


//------------------------------------------------------------------------------
//main function
//------------------------------------------------------------------------------
int main(int argc, char** argv) {
    //starting logger with maximum loglevel - later we will decrease it
    logstream::start("/tmp/ezemon.log","");
    INFO << "ezemon bld " << __DATE__ << " " << __TIME__;
    
    u8 fg, loglevel, verbosity;
    quitting = 0;
    string srv, key, pidfile, id, mac, capab;
    u16 mtu;
    
    //get config
#ifdef __OPENWRT__
    uci u("ezemon.main");
#else
    jsoncfg u("/etc/ezemon.json");
#endif
    
    srv = u.GetString("listen", "0.0.0.0:43120");
    fg = YesNo(u.GetString("foreground", "no"));
    loglevel = u.GetInt("loglevel", 255);
    verbosity = u.GetInt("verbosity", 1);
    mac = u.GetString("mac", "");
    id = u.GetString("id", "");
    capab = u.GetString("capabilities", "");
    key = u.GetString("key", "");
    pidfile = u.GetString("pidfile", "/tmp/ezemon.pid");
    mtu = u.GetInt("mtu", 1400);
    
    u16 keepalive_time = u.GetInt("keepalive_time", 300);
    u16 send_interim   = u.GetInt("send_interim", 10);
    keepalive_srv  = u.GetString("keepalive_srv", "192.168.144.252:43120,192.168.144.216:43120");
    
    //action control
    u16 ActionPeriod = u.GetInt("ActionPeriod",10);
    string Action = u.GetString("Action", "/lib/ezeleds.sh");
    u16 ActionCnt = 0;
    
    INFO << "Line:UCI ezemon.main done " << __DATE__ << " " << __TIME__;
    //split hostname and port
    url srvurl(srv);
    if(!srvurl.valid()){
        ERROR << "ezemon: can't interpret srv: " << srv;
        logstream::stop();
        exit(127);
    }
    
    //now daemonize and enter min loop
    DEBUG << "ezemon: starting with log level " << (int) loglevel;
    
    if(!fg){
        logstream::stop();
        BkgSignalHandler hnd = [](int sig){
            quitting = 1;
        };
        bkgfork("./", pidfile.c_str(), hnd);
        logstream::start("/tmp/ezemon.log","");
        DEBUG << "ezemon bld " << __DATE__ << " " << __TIME__;
    }
    
    logstream::me->level(loglevel);
    logstream::me->verbosity(verbosity);
    
    //--------------------------------------------------------------------------
    //main loop
    while(!quitting)
    try {
        
        monitor mon(
            mac,
			id,
			capab,
            [](string const & intrf, u64& in, u64& out){
                uci u("ezemon.usage");
                in = u.GetInt(intrf + "_in", 0);
                out= u.GetInt(intrf + "_out", 0);
            },
            [](string const & intrf, u64 const & in, u64 const & out){
                uci u("ezemon.usage");
                u.SetInt(intrf + "_in", in);
                u.SetInt(intrf + "_out", out);
                u.commit();
            }
        );
        EncStream encs(key, srv, mtu);
        time_t last_query_time = 0, keepalive_tout = 0, send_tout = 0;
        
        encs.handler([&mon, &encs, &last_query_time]
                    (const char* data, u16 len, ipaddr ip, u16 port)
        {
            last_query_time = time(NULL);
            ctrl_ip = ip;
            ctrl_port = port;
            DEBUG << "got: " << data << " from " << ip << ":" << port;
            string msg = ProcCmd(mon, encs, data, len);
            DEBUG << "answer: " << msg;
            encs.Send(msg, ip, port);
        });
        
        u8 err = 0;
        while(!err){
            if(quitting) {
		break;
            }
            if(++ActionCnt > ActionPeriod){
                ActionCnt = 0;
                ExecCmd(Action);
            }
            
            logstream::periodic();
            //to check if ezemon is started
            mon.poll();
            //INFO << "poll disabled " << __DATE__ << " " << __TIME__;
            
            time_t ct = time(NULL);
            if(ct > last_query_time + keepalive_time){
                //device is not active
                if(ct > keepalive_tout){
                    keepalive_tout = ct + keepalive_time;
                    keepalive(encs, mon);
                }
            }else{
                //ct - last_query_time <= keepalive_time
                //so we consider ourselves as active
                if(ct > send_tout){
                    send_tout = ct + send_interim;
                    sendgps(encs, mon);
                }
            }
            sleep(1);
        }
        //encs.stop(); 
        sleep(1);
    }catch(EzeException& e){
        ERROR << "exception " << e.what();
        sleep(1);
    }
   
    WARN << "quitting";
    logstream::stop();
    return 0;
}
