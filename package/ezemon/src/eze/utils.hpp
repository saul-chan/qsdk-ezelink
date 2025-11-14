 /**
 * @file log.hh
 * @brief definition of TLog class
 * @details class is responsible for logging
 * @author Alex Ivanov
 *
 */

#pragma once
#include "types.h"
#include <endian.h>

#include <vector>
using std::vector;

class SysException : public EzeException{
public:
    using EzeException::EzeException;
    string module() {
        return "utils";
    }
};

//-----------------------------------------------------------------------------
// NETWORKING
//-----------------------------------------------------------------------------

//masks
u8 mask2num(u32 mask);
inline u32 NumToMask(u8 num){
    if(num>=32) return 0xffffffff;
    
    return ((u32)1<<num) - 1;
}

inline u32 subnet(u32 base, u8 mask){
    return base & NumToMask(mask);
}

//ip protocols
u8 str2proto(string proto);
string proto2str(u8 num);

//name resolution
vector<ipaddr> resolve(string name);

//-----------------------------------------------------------------------------
// MISK UTILS
//-----------------------------------------------------------------------------
//exec cmd, param parsing
string ExecCmd(string cmd);
ezeres YesNo(string s);

//string utils
string TimeToString(time_t t);
vector<string> split(string in, char separator = ' ');

//------------------------------------------------------------------------------
// host endianess types
struct _be16;
struct _be32;
struct _be64;

struct _u16{
    union{
        u16 val;
        u8  as_pu8[2];
    };
    
    void operator = (_u16 v){ val = v.val; }
    void operator = (u16 v){ val = v; }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 2); }
    void operator = (_be16 v);
    
    _u16(){ val = 0; }
    _u16(const _u16& v){ val = v.val; }
    _u16(u16 v){ val = v; }
    _u16(u8 *pv){ memcpy(as_pu8, pv, 4); }
    _u16(_be16 v);
    
    u16 value(){return val;}
};

struct _u32{
    union{
        u32 val;
        u16 as_pu16[2];
        u8  as_pu8[4];
    };
    
    void operator = (_u32 v){ val = v.val; }
    void operator = (u32 v){ val = v; }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 4); }
    void operator = (_be32 v);
    
    _u32(){ val = 0; }
    _u32(const _u32& v){ val = v.val; }
    _u32(u32 v){ val = v; }
    _u32(u8 *pv){ memcpy(as_pu8, pv, 4); }
    _u32(_be32 v);
    
    u32 value(){return val;}
};

struct _u64{
    union{
        u64 val;
        u32 as_pu32[2];
        u16 as_pu16[4];
        u8  as_pu8[8];
    };
    
    void operator = (_u64 v){ val = v.val; }
    void operator = (u64 v){ val = v; }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 4); }
    void operator = (_be64 v);
    
    _u64(){ val = 0; }
    _u64(const _u64& v){ val = v.val; }
    _u64(u64 v){ val = v; }
    _u64(u8 *pv){ memcpy(as_pu8, pv, 8); }
    _u64(_be64 v);
    
    u64 value(){return val;}
};

//------------------------------------------------------------------------------
// big endian types
struct _be16{
    union{
        u16 val;
        u8  as_pu8[2];
    };
    
    void operator = (_be16 v){ val = v.val; }
    void operator = (u16 v){ val = htobe16(v); }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 2); }
    void operator = (_u16 v){ val = htobe16(v.val); }
    
    _be16(){ val = 0; }
    _be16(const _be16& v){ val = v.val; }
    _be16(u16 v){ val = htobe16(v); }
    _be16(u8 *pv){ memcpy(as_pu8, pv, 4); }
    _be16(_u16 v){ val = htobe16(v.val); }
    
    u16 value(){return be16toh(val);}
};

struct _be32{
    union{
        u32 val;
        u16 as_pu16[2];
        u8  as_pu8[4];
    };
    /*
    void operator = (_be32 v){ val = v.val; }
    void operator = (u32 v){ val = htobe32(v); }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 4); }
    void operator = (_u32 v){ val = htobe32(v.val); }
    */
    _be32(){ val = 0; }
    _be32(const _be32& v){ val = v.val; }
    _be32(u32 v){ val = htobe32(v); }
    _be32(u8 *pv){ memcpy(as_pu8, pv, 4); }
    _be32(_u32 v){ val = htobe32(v.val); }
    
    u32 value(){return be32toh(val);}
};

struct _be64{
    union{
        u64 val;
        u32 as_pu32[2];
        u16 as_pu16[4];
        u8  as_pu8[8];
    };
    
    /*
    void operator = (_be64 v){ val = v.val; }
    void operator = (u64 v){ val = htobe64(v); }
    void operator = (u8 *pv){ memcpy(as_pu8, pv, 8); }
    void operator = (_u64 v){ val = htobe64(v.val); }
    */
    
    _be64(){ val = 0; }
    _be64(const _be64& v){ val = v.val; }
    _be64(u64 v){ val = htobe64(v); }
    _be64(u8 *pv){ memcpy(as_pu8, pv, 8); }
    _be64(_u64 v){ val = htobe64(v.val); }
    
    u64 value(){return be64toh(val);}
};
