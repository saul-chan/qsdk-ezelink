/**
 * @file ezetypes.h
 * @brief main types used by eZeSpot
 * @details unsigned and signed types with fixed number of bits
 * @author Alex Ivanov
 *
 */
#ifndef __EZE_TYPES__
#define __EZE_TYPES__

#include "options.h"
#include <linux/types.h>

#ifndef __KERNEL__
#include <stdint.h>

typedef uint8_t     u8;
typedef uint16_t    u16;
typedef uint32_t    u32;
typedef uint64_t    u64;

typedef int8_t      s8;
typedef int16_t     s16;
typedef int32_t     s32;
typedef int64_t     s64;

typedef u8*         pu8;
typedef u16*        pu16;
typedef u32*        pu32;
typedef u64*        pu64;

#else
#include <linux/list.h> //for some old kernels
#endif //__KERNEL__

//------------------------------------------------------------------------------
//only for c++
// eze exception base class and some important includes
//------------------------------------------------------------------------------
#ifdef __cplusplus
#include <string>
#include <cstring>
#include <ostream>
#include <istream>
#include <sstream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <iomanip>
#include <endian.h>

using std::string;
using std::stringstream;
using std::to_string;

#ifdef __WITH_BOOST__
#include <boost/asio/ip/address.hpp>
#endif

class EzeException{
protected:
    string descr;
public:
    EzeException(string d){
        descr = d;
    }
    
    EzeException(string d, u32 val){
        descr = d + ", " + to_string(val);
    }
    
    EzeException(string d, string val){
        descr = d + ", " + val;
    }
    
    EzeException(string d, u32 val1, u32 val2){
        descr = d + ", " + to_string(val1) + ", " + to_string(val2);
    }
    
    EzeException(string d, string val1, string val2){
        descr = d + ", " + val1 + ", " + val2;
    }
    
    string what() {
        return string("in ") + module() + ": " + descr;
    }
    
    virtual string module() {
        return "none";
    }
};
#endif //__cplusplus

//------------------------------------------------------------------------------
//network
struct _ipaddr{
    union{
        u8 ipv4[4];
        u8 ipv6[16];
        u16 ip16[8];
        u32 ip32[4];
        u64 ip64[2];
    };
    u8 v6;

#ifdef __cplusplus
    string to_string(){
        char str[INET6_ADDRSTRLEN];
        if(!v6){
            if (inet_ntop(AF_INET, ipv4, str, INET6_ADDRSTRLEN) == NULL)
                throw EzeException("ip conversion failed");
        }
        else{
            if (inet_ntop(AF_INET6, ipv6, str, INET6_ADDRSTRLEN) == NULL)
                throw EzeException("ip conversion failed");
        }
        return str;
    }
    
    void from_string(const string& inp){
        bool isv6 = inp.find(':') != string::npos;
        int s = inet_pton( isv6 ? AF_INET6:AF_INET, inp.c_str(), ipv6);
        if (s <= 0) {
            throw EzeException("string->ip conversion failed of: ", inp);
        }
    }
    
    friend std::ostream& operator<<( std::ostream& output, _ipaddr& ip ) {
        output << ip.to_string();
        return output;
    }
    
    friend std::istream& operator>>( std::istream& input, _ipaddr& ip ) {
        string inp; input >> inp;
        ip.from_string(inp);
        return input;
    }
    
    _ipaddr(){
        v6 = 0;
        ip32[0] = 0;
    }
    
    _ipaddr(u32 v){
        v6 = 0;
        ip32[0] = v;
    }
    
    _ipaddr(string const & v){
        from_string(v);
    }
    
    _ipaddr(sockaddr_in* saddr){
        v6 = 0;
        ip32[0] = saddr->sin_addr.s_addr;
    }
    
    sockaddr_in to_sockaddr(){
        sockaddr_in sockaddr;
        sockaddr.sin_family = AF_INET;
        sockaddr.sin_addr.s_addr = ip32[0];
        return sockaddr;
    }
    
#ifdef __WITH_BOOST__
    _ipaddr(boost::asio::ip::address const & ip){
        if(ip.is_v4()){
            v6 = 0;
            ip32[0] =  htobe32(ip.to_v4().to_uint());
        }else{
            v6 = 1;
            auto bytes = ip.to_v6().to_bytes();
            for(u8 i=0; i<16; i++){
                ipv6[i] = bytes[i];
            }
        }
    }
    
    boost::asio::ip::address to_boost_ip(){
        if(!v6){
            return boost::asio::ip::make_address_v4(ip32[0]);
        }else{
            boost::asio::ip::address_v6::bytes_type bytes;
            for(u8 i=0; i<16; i++){
                bytes[i] = ipv6[i];
            }
            return boost::asio::ip::make_address_v6(bytes);
        }
    }
#endif //boost

    friend bool operator==(_ipaddr const& left, _ipaddr const& right) noexcept {
        if(left.v6 != right.v6) return false;
        if(!left.v6) return left.ip32[0] == right.ip32[0];
        return (left.ip64[0] == right.ip64[0]) && (left.ip64[1] == right.ip64[1]);
    }
    friend bool operator!=(_ipaddr const& left, _ipaddr const& right) noexcept {
        if(left.v6 != right.v6) return true;
        if(!left.v6) return left.ip32[0] != right.ip32[0];
        return (left.ip64[0] != right.ip64[0]) || (left.ip64[1] != right.ip64[1]);
    }
#endif //__cplusplus

} __attribute__((packed));

struct _macaddr{
    union{
        u8 mac8[8];
        u16 mac16[4];
        u32 mac32[2];
        u64 mac64;
    };

#ifdef __cplusplus
    string to_string(){
        char macStr[18];
        snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
            mac8[0], mac8[1], mac8[2], mac8[3], mac8[4], mac8[5]);
        return macStr;
    }
    
    void from_string(const string& v){
        int mac_[8];
        if(sscanf( v.c_str(), "%x:%x:%x:%x:%x:%x%*c",
            &mac_[0], &mac_[1], &mac_[2], &mac_[3], &mac_[4], &mac_[5]) > 5)
        {
            for(u8 i=0; i<6; i++)
                mac8[i] = mac_[i];
            return;
        }
        
        if(sscanf( v.c_str(), "%x-%x-%x-%x-%x-%x%*c",
            &mac_[0], &mac_[1], &mac_[2], &mac_[3], &mac_[4], &mac_[5]) > 5)
        {
            for(u8 i=0; i<6; i++)
                mac8[i] = mac_[i];
            return;
        }
        
        throw EzeException("string->mac conversion failed of: ", v);
    }
    
    friend std::ostream& operator<<( std::ostream& output, _macaddr& mac ) {
        output << mac.to_string();
        return output;
    }
    
    friend std::istream& operator>>( std::istream& input, _macaddr& mac ) {
        string inp; input >> inp;
        mac.from_string(inp);
        return input;
    }
    
    _macaddr(){
        mac64 = 0;
    }
    
    _macaddr(u64 const & v){
        mac64 = v;
    }
    
    _macaddr(const u8* v){
        mac64 = 0;
        memcpy(mac8,v,6);
    }
    
    _macaddr(string const & v){
        from_string(v);
    }
    
    friend bool operator==(_macaddr const& left, _macaddr const& right) noexcept {
        return left.mac64 == right.mac64;
    }
#endif //__cplusplus

} __attribute__((packed));

#ifdef __cplusplus
namespace std
{
    template <>
        struct hash<_ipaddr>
        {
            size_t operator()(_ipaddr const& v) const { 
                if (v.v6)
                    return v.ip32[0] ^ v.ip32[1] ^ v.ip32[2] ^ v.ip32[3];
                else
                    return v.ip32[0];
            }
        };
    
    template <>
        struct hash<_macaddr>
        {
            size_t operator()(_macaddr const& v) const { 
                return v.mac32[0] ^ v.mac32[1];
            }
        };
}
#endif //c++

typedef struct _ipaddr  ipaddr;
typedef struct _macaddr macaddr;

//type for results - can be s32 s64 or s16 depending on architecture
typedef s32             ezeres;

//error codes
#define EZE_OK          0       //result is ok
#define EZE_ENOMEM      1       //error - no memeory left
#define EZE_ENOTFOUND   2       //error - not found
#define EZE_EIOFAIL     3       //error - i/o failed
#define EZE_EAGAIN      4       //error - try again later
#define EZE_NOTSUPP     5       //error - not supported
#define EZE_EINVARG     6       //error - invalid argument
#define EZE_ETOUT       7       //error - timeout
#define EZE_EQUIT       8       //error - proc quited unexpectedly

#ifndef __KERNEL__
#define BIT(nr)         (1UL << (nr))
#endif //__KERNEL__

#endif // __EZE_TYPES__
