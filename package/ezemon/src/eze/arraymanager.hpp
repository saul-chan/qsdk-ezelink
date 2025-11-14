/*
 * memory manager for arrays of structures
 */

#include "types.h"

#include <vector>
#include <memory>
#include <list>
#include <mutex>

using std::list;
using std::vector;
using std::shared_ptr;
using std::make_shared;
using std::mutex;

class ArrayManager{
    vector<u8> used_;
    list<u32> free_;
    mutex mut_;

public:
    
    ArrayManager(u32 size){
        resize(size);
    }
    
    ArrayManager(){
        used_.clear();
        free_.clear();
    }
    
    void resize(u32 size){
        used_.assign(size,0);
        for(u32 i=0; i<size; i++)
            free_.push_back(i);
    }
    
    s32 get(){
        mut_.lock();
        if(free_.size() == 0)
            return -1;
        s32 ind = free_.front();
        free_.pop_front();
        used_[ind] = 1;
        mut_.unlock();
        return ind;
    }
    
    void put(u32 ind){
        mut_.lock();
        free_.push_back(ind);
        used_[ind] = 0;
        mut_.unlock();
    }
    
    bool used(u32 ind){
        mut_.lock();
        bool res = used_[ind];
        mut_.unlock();
        return res;
    }
    
    u32 size(){
        return used_.size()-free_.size();
    }
};
