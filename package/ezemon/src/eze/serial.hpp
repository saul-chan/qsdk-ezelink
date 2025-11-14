/*

*/

#pragma once

// System headers
#include "types.h"
#include "log.hpp"
#include <fstream> // For file I/O (reading/writing to COM port)
#include <sstream>
#include <fcntl.h>
#include <termios.h> // POSIX terminal control definitions (struct termios)
#include <cstring>
#include <string>
#include <vector>

class serial {
public:
    class SerialException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "serial";
        }
    };
    
    struct options{
        string device;
        u32 baudRate;
        u32 bufSize;
    };

private:
    string device_;
    struct termios tty_;
    int fd_;
    u32 bufSize_;
    
    termios GetTermios(){
        if(fd_ <= 0)
            throw SerialException("get termios while not open");
        struct termios tty;
        memset(&tty, 0, sizeof(tty));
        
        // Get current settings (will be stored in termios structure)
        if(tcgetattr(fd_, &tty) != 0)
            throw SerialException("get termios failed");
        return tty;
    }
    
    void InitTermios(){
        tty_.c_cflag     &=  ~CSIZE;        // CSIZE is a mask for the number of bits per character
        tty_.c_cflag     |=  CS8;           // Set to 8 bits per character
        tty_.c_cflag     &=  ~CRTSCTS;      // Disable hadrware flow control (RTS/CTS)
        tty_.c_cflag     |=  CREAD | CLOCAL;// Turn on READ & ignore ctrl lines (CLOCAL = 1)
        
        tty_.c_oflag     =   0;              // No remapping, no delays
        tty_.c_oflag     &=  ~OPOST;         // Make raw
        
        tty_.c_iflag     &= ~(IXON | IXOFF | IXANY); // Turn off s/w flow ctrl
        tty_.c_iflag     &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP|INLCR|IGNCR|ICRNL);
        
        tty_.c_lflag     &= ~ICANON;         // Turn off canonical input, which is suitable for pass-through
        tty_.c_lflag     &= ~ECHOE;          // Turn off echo erase (echo erase only relevant if canonical input is active)
        tty_.c_lflag     &= ~ECHONL;
        tty_.c_lflag     &= ~ISIG;           // Disables recognition of INTR (interrupt), QUIT and SUSP (suspend) characters
    }

    void SetTermios(){
        // Flush port, then apply attributes
        tcflush(fd_, TCIFLUSH);

        if(tcsetattr(fd_, TCSANOW, &tty_) != 0){
            throw SerialException("seting terminal attributes failed");
        }
    }
    
public:
    //--------------------------------------------------------------------------
    // PUBLIC  MEMBERS
    // operational status
    bool operational(){
        return (fd_ > 0);
    }

    //Constructor that sets up serial port with the basic (required) parameters.
    serial(const options& ops){
        device_ = ops.device;
        bufSize_ = ops.bufSize;
        InitTermios();
        baudrate(ops.baudRate);
        timeout(0,0);
        open();
        SetTermios();
    }

    ~serial() {
        try {
            close();
        } catch(...) {
            // We can't do anything about this!
            // But we don't want to throw within destructor, so swallow
        }
    }
    
    //--------------------------------------------------------------------------
    //parity
    inline void parity(bool ena){
        if(ena)
            tty_.c_cflag &= ~PARENB;
        else
            tty_.c_cflag |= PARENB;
    }
    inline bool parity(){ return tty_.c_cflag&PARENB; }
    
    //--------------------------------------------------------------------------
    //stop bit
    inline void stopbit(bool ena){
        if(ena)
            tty_.c_cflag &= ~CSTOPB;
        else
            tty_.c_cflag |= CSTOPB;
    }
    inline bool stopbit(){ return tty_.c_cflag&CSTOPB; }
    
    //--------------------------------------------------------------------------
    //baudrate
    inline void baudrate(u32 baudRate){
        cfsetispeed(&tty_, baudRate);
        cfsetospeed(&tty_, baudRate);
    }
    inline u32 baudrate(){ return cfgetospeed(&tty_); }
    
    //--------------------------------------------------------------------------
    //timeout
    inline void timeout(u32 vmin, u32 vtime){
        tty_.c_cc[VTIME] = vtime;
        tty_.c_cc[VMIN] = vmin;
    }
    inline u32 vmin(){ return tty_.c_cc[VMIN]; }
    inline u32 vtime(){ return tty_.c_cc[VTIME]; }
    
    //--------------------------------------------------------------------------
    //echo
    inline void echo(bool ena){
        if(ena)
            tty_.c_lflag &= ~ECHO;
        else
            tty_.c_lflag |= ECHO;
    }
    inline bool echo(){ return tty_.c_cflag&CSTOPB; }
    
    //--------------------------------------------------------------------------
    //open/close/read/write
    void open(){
        //logmessage log(__FILE__, __LINE__, logmessage::debug);
        //log << "serial: opening COM port " << device_;
        
        fd_ = ::open(device_.c_str(), O_RDWR);
        // Check status
        if(fd_ == -1)
            throw SerialException("Could not open device ", device_);
        
    }
    
    void close(){
        if(fd_ != -1) {
            auto retVal = ::close(fd_);
            if(retVal != 0)
                throw SerialException("close() failed", device_);
            fd_ = -1;
        }
    }
    
    void write(const string& data) {
        if(fd_ < 0)
            throw SerialException("write() while not open");
        
        int writeResult = ::write(fd_, data.c_str(), data.size());
        
        // Check status
        if (writeResult == -1) {
            close();
            throw SerialException("write failed");
        }
    }
    
    string read(){
        if(fd_ <= 0)
            throw SerialException("read() while not opened");
        
        char buf[bufSize_];
        string res;
        int n;
        
        do{
            n = ::read(fd_, buf, bufSize_);
            
            // Error Handling
            if(n < 0) {
                // Read was unsuccessful
                close();
                throw SerialException("read failed");
            }
            
            res += string(buf, n);
        }while((u32) n == bufSize_);
        
        return res;
    }
};
