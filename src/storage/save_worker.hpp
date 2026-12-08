#pragma once
#include "profile_store.hpp"
#include "worker_thread.hpp"
// The producer coalesces snapshots; only the worker mutates Store sequence/slot.
class SaveWorker12 {
    SingleJobWorker worker_;
    struct Snapshot { platformer::World world{};platformer::Player player{};session09::Stats stats{}; } active_,queued_;
    session10::Store* store_=nullptr; bool queuedValid_=false, success_=false;
    std::uint32_t failedWrites_=0;
    static void task(void* p){auto& s=*static_cast<SaveWorker12*>(p);s.success_=s.store_->save(s.active_.world,s.active_.player,s.active_.stats);}
    void launch(){if(!queuedValid_)return;active_=queued_;queuedValid_=false;if(!worker_.submit(task,this)){task(this);report();}}
    void report(){if(success_)saved=true;else ++failedWrites_;error=!success_;}
public:
    bool saved=false,error=false;
    std::uint32_t failedWrites() const {return failedWrites_;}
    void init(session10::Store& s){store_=&s;worker_.init("JK save IO",0x38);}
    void pump(){if(worker_.poll())report();if(!worker_.busy())launch();}
    void request(const platformer::World& w,const platformer::Player& p,const session09::Stats& s){queued_={w,p,s};queuedValid_=true;pump();}
    void flush(){if(worker_.busy()){worker_.wait();report();}launch();if(worker_.busy()){worker_.wait();report();}}
    void reset(bool value){flush();saved=value;error=false;}
    void shutdown(){flush();worker_.close();}
};
