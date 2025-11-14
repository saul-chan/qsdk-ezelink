
#include "types.h"     //common definitions for log plugins
#include "log.hpp"
#include "utils.hpp"
#include "url.hpp"
#include "bkgfork.hpp"

//network
#include <arpa/inet.h>
#include <sys/socket.h>
#include <errno.h> //For errno - the error number
#include <netdb.h> //hostent
#include <netinet/ip.h>
#include <netinet/in.h>
#include <netinet/udp.h>

//encryption
#include "mbedtls/config.h"
#include "mbedtls/platform.h"
#include "mbedtls/aes.h"
#include "mbedtls/md.h"
#include "mbedtls/platform_util.h"
#define AES_BLOCKLEN    16

//extra STL
#include <unordered_set>
#include <unordered_map>
#include <memory>
#include <thread>

using std::unordered_set;
using std::unordered_map;
using std::shared_ptr;
using std::make_shared;
using std::thread;
using std::cerr;
//------------------------------------------------------------------------------
// encrypted connection
//------------------------------------------------------------------------------
class EncStream{
public:
    
    typedef std::function<void(const char* data, u16 len, ipaddr ip, u16 port)> RxHandler;
    
    class ESException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "encrypted stream";
        }
    };

private:

    struct header{
        u16 len; //len of the DECRYPTED msg
        u16 offset;
        u32 seq;
        u8  iv[AES_BLOCKLEN];
    };
    
    class enc_msg{
        time_t expires_;
        u8 valid_;
        u16 rxed_len_;
        unordered_set<u16> rxed_blocks_;
        void proc_data_(u8* buffer, int n){
            u16 data_len;
            header* hdr = (struct header* ) buffer;
            auto search = rxed_blocks_.find(hdr->offset);
            if (search != rxed_blocks_.end())
                return; //duplicated packet
            rxed_blocks_.insert(hdr->offset);
            if(hdr->offset == 0){
                data_len = n-sizeof(header);
                memcpy(iv,hdr->iv,AES_BLOCKLEN);
                memcpy(data.data(), buffer+sizeof(header), data_len);
            }else{
                data_len = n-sizeof(header)+AES_BLOCKLEN;
                
                if((u32)data.size() < (u32)(ntohs(hdr->offset)*AES_BLOCKLEN + data_len)){
                    valid_ = false;
                    //INFO << (u32)data.size() << " < " << (u32)(ntohs(hdr->offset)*AES_BLOCKLEN + data_len) << "!!\n";
                    return;
                }
                
                memcpy(data.data() + ntohs(hdr->offset)*AES_BLOCKLEN, buffer+sizeof(header)-AES_BLOCKLEN, data_len);
            }
            rxed_len_ += data_len;
            INFO << "added " << data_len << " bytes\n";
        }
    public:
        vector<u8> data;
        u16 len;
        u16 port;
        ipaddr ip;
        u8 iv[AES_BLOCKLEN];
        enc_msg() {}
        enc_msg(u8* buffer, int n, struct sockaddr_in* rx_from) {
            valid_ = true;
            rxed_len_ = 0;
            expires_ = time(NULL);
            add(buffer, n, rx_from);
        }
        void add(u8* buffer, int n, struct sockaddr_in* rx_from){
            if((u32)n < sizeof(header))
                return;
            
            header* hdr = (struct header* ) buffer;
            if(data.size()){
                //this is not the first packet - verify identity
                ipaddr _ip(rx_from);
                u16 _port = htons(rx_from->sin_port);
                if((len != htons(hdr->len)) || (ip != _ip) || (port != _port)){
                    expires_ = time(NULL)+2;
                    valid_ = false;
                    return;
                }
                proc_data_(buffer, n);
            }else{
                //first packet
                ip = rx_from;
                len = htons(hdr->len);
                port = htons(rx_from->sin_port);
                u8 reminder = len % AES_BLOCKLEN;
                size_t aes_len = reminder ? len + AES_BLOCKLEN - reminder : len;
                data.resize(aes_len);
                proc_data_(buffer, n);
            }
        }
        bool can_delete(time_t ct){
            if(ct > expires_)
                return true;
            return false;
        }
        bool ready(){
            if(valid_ && (rxed_len_>=len))
                return true;
            return false;
        }
    };
    
    int sock_;
    u16 mtu_;
    u8 quitting_;
    mbedtls_aes_context aes_ctx_;
    RxHandler handler_;
    shared_ptr<thread> rx_thread_;
    u8 buffer_[4096];
    time_t expiry_tout_;
    struct sockaddr_in rx_from_;
    
    unordered_map<u32, enc_msg> messages_; // !! later has to match ip & port
    
    //--------------------------------------------------------------------------
    //encryption functions
    void aes_init_(string const & key){
        unsigned char digest[32];
        int i, ret;
        size_t keylen = key.size();
        mbedtls_md_context_t sha_ctx;
        
        memset( digest, 0,  32 );
        
        mbedtls_aes_init( &aes_ctx_ );
        mbedtls_md_init( &sha_ctx );
        
        ret = mbedtls_md_setup( &sha_ctx, mbedtls_md_info_from_type( MBEDTLS_MD_SHA256 ), 1 );
        if( ret != 0 )
        {
            mbedtls_printf( "  ! mbedtls_md_setup() returned -0x%04x\n", -ret );
            throw ESException("sha setup failed");
        }
        
        for( i = 0; i < 193; i++ )
        {
            mbedtls_md_starts( &sha_ctx );
            mbedtls_md_update( &sha_ctx, digest, 32 );
            mbedtls_md_update( &sha_ctx, (const unsigned char *)key.data(), keylen);
            mbedtls_md_finish( &sha_ctx, digest );
        }

        mbedtls_aes_setkey_enc( &aes_ctx_, digest, 256 );
        //*MEM_LEAK FIX*/
        mbedtls_md_free(&sha_ctx);
    }
    
    void aes_decrypt_(vector<u8>& v, u8* iv){
        /*
        std::cout << "decrypting: len " << v.size();
        std::cout << "\ndecrypting: iv";
        for(u8 i=0; i<AES_BLOCKLEN; i++)
            std::cout << " " << std::hex << (int) iv[i];
        std::cout << "\ndecrypting: v";
        for(u16 i=0; i<v.size(); i++)
            std::cout << " " << std::hex << (int) v[i];
        std::cout << "\n";
        */
        size_t iv_off=0;
        u8 iv_copy[AES_BLOCKLEN]; memcpy(iv_copy,iv,AES_BLOCKLEN);
        u8* data = v.data();
        mbedtls_aes_crypt_ofb(&aes_ctx_, v.size(), &iv_off, iv, data, data);
    }
    
    size_t aes_encrypt_(string& v, u8* iv)
    {
        /*
        std::cout << "encrypting: len " << v.size();
        std::cout << "\nencrypting: iv";
        for(u8 i=0; i<AES_BLOCKLEN; i++)
            std::cout << " " << std::hex << (int) iv[i];
        std::cout << "\nencrypting: v";
        for(u16 i=0; i<v.size(); i++)
            std::cout << " " << std::hex << (int) v[i];
        std::cout << "\n";
        */
        u16 len = v.size();
        v.append((size_t)AES_BLOCKLEN, (char) 0);
        u8 reminder = len % AES_BLOCKLEN;
        size_t aes_len = reminder ? len + AES_BLOCKLEN - reminder : len;
        size_t iv_off=0;
        u8* data = (u8*) v.data();
        mbedtls_aes_crypt_ofb(&aes_ctx_, aes_len, &iv_off, iv, data, data);
        return aes_len;
    }
    
    //--------------------------------------------------------------------------
    //rx path
    void process_msg_(enc_msg& msg){
        aes_decrypt_(msg.data, msg.iv);
        
        DEBUG << "process_msg"; 
        if(handler_)
            handler_((const char*) msg.data.data(), msg.len, msg.ip, msg.port);
    }
    
    void rxed_(int n, int addrlen){
        header* hdr = (struct header* ) buffer_;
        DEBUG << "rxed_"; 
        auto it = messages_.find(hdr->seq);
        if(it == messages_.end()){
            //create message
            enc_msg message(buffer_, n, &rx_from_);
            if(message.ready())
                process_msg_(message);
            else
                messages_[hdr->seq] = message;
        }else{
            auto& message = it->second;
            message.add(buffer_, n, &rx_from_);
            if(message.ready()){
                process_msg_(message);
                messages_.erase(it);
            }
        }
        
        time_t ct = time(NULL);
        if(ct > expiry_tout_){
            expiry_tout_ = ct + 2;
            auto it = messages_.begin();
            while(it != messages_.end()){
                if(it->second.can_delete(ct)){
                    it = messages_.erase(it);
                }else{
                    ++it;
                }    
            }
        }
        
    }
    
public:
    
    void handler( RxHandler h) { handler_ = h; }
    
    EncStream(string const & key, string const & listen, u16 mtu): mtu_(mtu)
    {
        aes_init_(key);
        
        struct sockaddr_in servaddr; 
        
        // Creating socket file descriptor 
        if ( (sock_ = socket(AF_INET, SOCK_DGRAM, 0)) < 0 )
            throw ESException("failed to create sock");
        
        memset(&servaddr, 0, sizeof(servaddr)); 
        
        url url_(listen);
        if(!url_.valid())
            throw ESException("can't interpret the server name");
        auto ips = resolve(url_.host());
        if(ips.size() < 1)
            throw ESException("can't resolve server");
        inet_pton(AF_INET, ips[0].to_string().c_str(), &servaddr.sin_addr);
        u16 port = url_.port();
        if(port == 80)
            port = 43120;
        // Filling server information 
        servaddr.sin_family    = AF_INET; // IPv4 
        servaddr.sin_port = htons(port); 
         
        // Bind the socket with the server address 
        if ( bind(sock_, (const struct sockaddr *)&servaddr,  
                sizeof(servaddr)) < 0 ) 
            throw ESException("can't bind sock");
      
        DEBUG << "Bind Socket" << servaddr.sin_port;
        quitting_ = false;
        expiry_tout_ = time(NULL)+2;
        rx_thread_ = make_shared<thread>([this]{
            while(!quitting_){
                int n;
                socklen_t len;
                memset(&rx_from_, 0, sizeof(rx_from_));
                n = recvfrom(sock_, (char *)buffer_, 4096,  
                            0/*MSG_WAITALL*/, ( struct sockaddr *) &rx_from_, 
                            &len);
                if(n <= 0)
                    continue;
                DEBUG << "Recieved ";
                rxed_(n,len);
            }
        });
    }
    
    void Send(string& data, ipaddr ip, u16 port){
        //generate iv
        if(data.size() > 65500)
            return;
        header hdr;
        hdr.len = htons(data.size());
        hdr.seq = rand() % 256;
        hdr.seq += (rand() % 256) << 8;
        hdr.seq += (rand() % 256) << 16;
        hdr.seq += (rand() % 256) << 24;
        u8 iv[AES_BLOCKLEN]; //this will be overwritten by ofb
        for(u8 i=0; i<AES_BLOCKLEN; i++){
            hdr.iv[i] = rand() % 256;
            iv[i] = hdr.iv[i];
        }

        size_t aes_len = aes_encrypt_(data, iv);
        sockaddr_in cliaddr = ip.to_sockaddr();
        cliaddr.sin_port = htons(port);
        
        //send first packet
        vector<u8> packet(mtu_);
        memcpy(packet.data(), (char*) &hdr, sizeof(hdr));
        header* _hdr = (header*) packet.data();
        _hdr->offset=0;
        u16 totblocks = aes_len / AES_BLOCKLEN;
        u16 nblocks = (mtu_ - sizeof(hdr)) / AES_BLOCKLEN; //blocks per packet
        u16 tosend = aes_len + sizeof(hdr) <= mtu_ ? aes_len : nblocks*AES_BLOCKLEN;
        u16 offset = nblocks;
        
        memcpy(packet.data()+sizeof(hdr), data.data(), tosend);
        sendto(sock_, (char*) packet.data(), tosend+sizeof(hdr),  
            0, (const struct sockaddr *) &cliaddr, sizeof(cliaddr));
        
        nblocks = (mtu_ - sizeof(hdr) + AES_BLOCKLEN) / AES_BLOCKLEN; //blocks per packet
        while(offset < totblocks){
            tosend = (totblocks - offset)*AES_BLOCKLEN;
            tosend = tosend + sizeof(hdr) - AES_BLOCKLEN <= mtu_ ? tosend : nblocks*AES_BLOCKLEN;
            memcpy(packet.data()+sizeof(hdr)-AES_BLOCKLEN,
                data.data() + offset*AES_BLOCKLEN, tosend);
            _hdr->offset = htons(offset);
            sendto(sock_, packet.data(), tosend+sizeof(hdr)-AES_BLOCKLEN,
                0, (const struct sockaddr *) &cliaddr, sizeof(cliaddr));
            offset += tosend / AES_BLOCKLEN;
        }
    }
    
    ~EncStream(){
        //*MEM_LEAK FIX*/ 
        mbedtls_aes_free(&aes_ctx_);
        stop();
        rx_thread_->join();
        close(sock_);
    }
    void stop() { 
        //string outp = ExecCmd("cat /tmp/destructor");
	quitting_ = true; 
    } 
};
