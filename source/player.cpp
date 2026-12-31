#include "player.hpp"
#include "catalog.hpp"
#include <switch.h>
#ifdef HH_ENABLE_MPV
#include <mpv/client.h>
#include <mpv/render.h>
#include <cstring>
#include <fstream>

bool playerAvailable() { return true; }

std::string playVideo(const std::string& url,const std::string& caFile) {
    if(!hh::validMediaUrl(url)) return "Invalid HTTPS media URL.";
    if(!std::ifstream(caFile).good()) return "Missing CA bundle.";
    mpv_handle* mpv=mpv_create();
    if(!mpv) return "mpv_create failed.";
    auto opt=[&](const char* key,const char* value){return mpv_set_option_string(mpv,key,value)>=0;};
    if(!opt("config","no") || !opt("terminal","no") || !opt("vo","libmpv") ||
       !opt("hwdec","no") || !opt("tls-verify","yes") ||
       !opt("tls-ca-file",caFile.c_str()) ||
       !opt("network-timeout","15") || !opt("demuxer-max-bytes","24MiB") ||
       !opt("demuxer-max-back-bytes","8MiB")) {
        mpv_terminate_destroy(mpv); return "Incompatible libmpv options; check port.";
    }
    if(mpv_initialize(mpv)<0) { mpv_terminate_destroy(mpv); return "mpv_initialize failed."; }
    mpv_render_context* render=nullptr;
    mpv_render_param init[]={{MPV_RENDER_PARAM_API_TYPE,const_cast<char*>(MPV_RENDER_API_TYPE_SW)},{MPV_RENDER_PARAM_INVALID,nullptr}};
    int rc=mpv_render_context_create(&render,mpv,init);
    if(rc<0) { mpv_terminate_destroy(mpv); return std::string("SW render unavailable: ")+mpv_error_string(rc); }

    Framebuffer fb{};
    consoleExit(nullptr);
    bool created=R_SUCCEEDED(framebufferCreate(&fb,nwindowGetDefault(),960,540,PIXEL_FORMAT_RGBX_8888,2));
    bool linear=created && R_SUCCEEDED(framebufferMakeLinear(&fb));
    std::string error;
    if(!linear) error="Framebuffer init failed.";
    else {
        int size[]={960,540};
        char format[]="rgb0";
        const char* load[]={"loadfile",url.c_str(),"replace",nullptr};
        rc=mpv_command_async(mpv,1,load);
        if(rc<0) error=mpv_error_string(rc);
        PadState pad; padInitializeDefault(&pad);
        bool done=!error.empty(), ready=false;
        auto start=armGetSystemTick();
        auto cmd=[&](const char* a,const char* b,const char* c=nullptr){
            const char* args[]={a,b,c,nullptr}; mpv_command_async(mpv,0,args);
        };
        while(!done && appletMainLoop()) {
            padUpdate(&pad); auto keys=padGetButtonsDown(&pad);
            if(keys&(HidNpadButton_B|HidNpadButton_Plus)){done=true;continue;}
            if(keys&HidNpadButton_A) cmd("cycle","pause");
            if(keys&HidNpadButton_Left) cmd("seek","-10");
            if(keys&HidNpadButton_Right) cmd("seek","10");
            if(keys&HidNpadButton_L) cmd("seek","-60");
            if(keys&HidNpadButton_R) cmd("seek","60");
            if(keys&HidNpadButton_Up) cmd("add","volume","5");
            if(keys&HidNpadButton_Down) cmd("add","volume","-5");
            for(;;) {
                auto* ev=mpv_wait_event(mpv,0);
                if(ev->event_id==MPV_EVENT_NONE)break;
                if(ev->event_id==MPV_EVENT_FILE_LOADED)ready=true;
                if(ev->event_id==MPV_EVENT_COMMAND_REPLY && ev->reply_userdata==1 && ev->error<0) {
                    error=mpv_error_string(ev->error);done=true;
                }
                if(ev->event_id==MPV_EVENT_END_FILE) {
                    auto* end=static_cast<mpv_event_end_file*>(ev->data);
                    if(end && end->reason==MPV_END_FILE_REASON_ERROR)error=mpv_error_string(end->error);
                    done=true;
                }
                if(ev->event_id==MPV_EVENT_SHUTDOWN)done=true;
            }
            if(done)break;
            if(!ready && armTicksToNs(armGetSystemTick()-start)>30000000000ULL) {
                error="Playback startup timed out.";break;
            }
            u32 pitch=0;
            void* pixels=framebufferBegin(&fb,&pitch);
            if(!pixels){error="Framebuffer unavailable.";break;}
            size_t stride=pitch;
            mpv_render_param params[]={
                {MPV_RENDER_PARAM_SW_SIZE,size},
                {MPV_RENDER_PARAM_SW_FORMAT,format},
                {MPV_RENDER_PARAM_SW_STRIDE,&stride},
                {MPV_RENDER_PARAM_SW_POINTER,pixels},
                {MPV_RENDER_PARAM_INVALID,nullptr}
            };
            mpv_render_context_update(render);
            rc=mpv_render_context_render(render,params);
            framebufferEnd(&fb);
            if(rc<0){error=mpv_error_string(rc);break;}
            mpv_render_context_report_swap(render);
        }
    }
    mpv_render_context_free(render);
    mpv_terminate_destroy(mpv);
    if(created)framebufferClose(&fb);
    consoleInit(nullptr);
    return error;
}
#else
bool playerAvailable() { return false; }
std::string playVideo(const std::string&,const std::string&) {
    return "Catalog build: rebuild with PLAYER=1 and compatible libmpv.";
}
#endif
