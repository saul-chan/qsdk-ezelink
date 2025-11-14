/*
format is like this:
1540375502 32727949439702 4948191814974 - timestamp <in bytes> <out bytes>
1540375502 4901718 618163 4901718 618163 - timestamp <avg in bytes/s> <avg out bytes/s> <max in bytes/s> <max out bytes/s>
...

uses logrotate class
 base filename, max allowed size of all the files, max size of one file, max rotation time
*/
#include <functional> //function
#include <fstream>
#include <stdio.h> // rename 
#include <sys/stat.h> //stat
#include "utils.hpp"

class logrotate{
public:
    typedef std::function<void(string)> callback;
    class RotException : public EzeException{
    public:
        using EzeException::EzeException;
        string module() {
            return "logrotate";
        }
    };
private:
    std::ofstream of_;
    callback start_;
    callback stop_;
    string base_;
    u32 maxsize_;
    time_t rottime_;
    u32 interim_;
    u32 maxfiles_;
    
    void delete_old(){
        auto res = ExecCmd("ls -t " + base_ + "*");
        auto files = split(res, '\n');
        while(files.size() > maxfiles_){
            remove(files.back().c_str());
            files.pop_back();
        }
    }
public:
    
    logrotate(const string base)
    {
        base_ = base;
        interim_ = 3600;
        maxsize_ = 1024000;
        maxfiles_= 5;
        
        //if there's _current file - rename it
        time_t ct = time(NULL);
        rottime_ = ct + interim_;
        string newname = base + '_' + to_string(ct);
        rename(base.c_str(),newname.c_str());
        of_.open(base);
        delete_old();
        if(start_) start_(base_);
    }
    
    std::ostream* stream(){ return &of_; }
    void start_cb(callback cb){ start_ = cb; }
    void stop_cb(callback cb){ stop_ = cb; }
    void rottime(u32 sec) { rottime_ = sec; }
    void maxsize(u32 size) { maxsize_ = size; }
    void maxfiles(u32 num) { maxfiles_ = num; }
    
    void flush(){ of_.flush(); }

    //if rotation is required - rotate
    void check()
    {
        of_.flush();
        struct stat st;
        stat(base_.c_str(), &st);
        time_t ct = time(NULL);
        if((st.st_size >= maxsize_) || (ct >= rottime_)){
            if(stop_) stop_(base_);
            of_.close();
            rottime_ = ct + interim_;
            string newname = base_ + '_' + to_string(ct);
            rename(base_.c_str(),newname.c_str());
            of_.open(base_);
            delete_old();
            if(start_) start_(base_);
        }
    }
};
