 /**
 * @author Alex Ivanov
 */
#include "utils.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>
using std::stringstream;
using std::cerr;
//-----------------------------------------------------------------------------
// NETWORKING
//-----------------------------------------------------------------------------

//masks
u8 MaskToNum(ipaddr mask){
    for (s8 i=31; i>=0; i--){
        if(mask.ip32[0] & (1<<i)) return i+1;
    }
    return 0;
}

//ip protocols
const char* ip_proto_names[] = {
    "ICMP", "IGMP", "IPIP", "TCP",  "EGP",  "PUP",  "UDP",  "IDP",  "TP",   "DCCP",
    "IPV6", "RSVP", "GRE",  "ESP",  "AH",   "MTP",  "SCTP", "UDPLITE", "MPLS"
};

const u8 ip_proto_numbers[] = {
    1,      2,      4,      6,      8,      12,     17,     22,     29,     33,
    41,     46,     47,     50,     51,     92,     132,    136,    137
};

//ip proto string to number
u8 str2proto(string proto){
    for (u8 i=0; i<sizeof(ip_proto_numbers); i++){
        if(!proto.compare(ip_proto_names[i])) return ip_proto_numbers[i];
    }
    return 0;
}

//ip proto number to string
string proto2str(u8 num){
    for (u8 i=0; i<sizeof(ip_proto_numbers); i++){
        if(num == ip_proto_numbers[i]) return ip_proto_names[i];
    }
    return string("<unknown proto> ") + to_string((int)num);
}

//name resolution
#include <netdb.h>
#include <arpa/inet.h>
vector<ipaddr> resolve(string name){
    vector<ipaddr>ips;
    struct addrinfo *result, *rp;
    if(getaddrinfo(name.c_str(), NULL, NULL, &result) != 0){
        return ips;
    }
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        struct sockaddr_in *p = (struct sockaddr_in *) rp->ai_addr;
        ipaddr ip; ip.ip32[0] = p->sin_addr.s_addr;
        if(ips.size() && (ip == ips[0]))
            continue;
        ips.push_back(ip);
    }
    freeaddrinfo(result);
    return ips;
}

//-----------------------------------------------------------------------------
// MISK UTILS
//-----------------------------------------------------------------------------

//exec cmd, param parsing
string ExecCmd(string cmd){
    FILE *fp;
    char *ln = NULL;
    size_t len = 0;
    string res;

    fp = popen(cmd.c_str(), "re");
    if (fp == NULL){
        /* Handle error */
        std::cerr << "error opening pipe: " << cmd << "\n";
        throw SysException( "error opening pipe: ", cmd);}
    while (getline(&ln, &len, fp) != -1)
        res += string(ln) + "\n";
    if (pclose(fp) == -1) {
        /* Error reported by pclose() */
         free(ln);
        std::cerr << "error closing pipe: " << cmd << "\n";
        throw SysException( "error closing pipe: ", cmd);
    } else {
         free(ln);
        return res;
    }
}

ezeres YesNo(string s){
    if(!s.compare("yes") || !s.compare("y") || !s.compare("true") || !s.compare("1"))
        return 1;
    return 0;
}

//string utils
string TimeToString(time_t t){
    return std::to_string(t);
};

vector<string> split(string in, char separator){
    std::stringstream ss(in);
    vector<string> vec;
    string s;
    while(getline(ss,s,separator)){
        if(s.size())
            vec.push_back(s);
    }
    return vec;
}

//------------------------------------------------------------------------------
//endianess types

void _u16::operator = (_be16 v) { val = be16toh(v.val); }
void _u32::operator = (_be32 v) { val = be32toh(v.val); }
void _u64::operator = (_be64 v) { val = be64toh(v.val); }

_u16::_u16(_be16 v){ val = be16toh(v.val); }
_u32::_u32(_be32 v){ val = be32toh(v.val); }
_u64::_u64(_be64 v){ val = be64toh(v.val); }
