#pragma once
#include <WebServer.h>
#include <Update.h>
#include <mbedtls/sha256.h>
#include "Protocol.h"
#include "Provisioning.h"
#ifndef HVRH_UPDATE_KEY
#define HVRH_UPDATE_KEY "UNCONFIGURED"
#endif
namespace hvrh {
// Application-partition OTA only. Requires a provisioned secret on both ends.
class UpdateService {
 WebServer server_{80};Role role_;const char* tag_=nullptr;bool started_=false,shaActive_=false,receiving_=false,okay_=false,found_=false;
 uint32_t count_=0,expected_=0;char tail_[128]={};size_t tailSize_=0;String expectedSha_,error_;
 mbedtls_sha256_context sha_;
 bool authorized(){return strlen(HVRH_UPDATE_KEY)>=24&&server_.header("X-HVRH-Key")==HVRH_UPDATE_KEY;}
 void fail(const char* reason){okay_=false;error_=reason;if(receiving_)Update.abort();if(shaActive_){mbedtls_sha256_free(&sha_);shaActive_=false;}receiving_=false;}
 void upload(){
  auto& u=server_.upload();
  if(u.status==UPLOAD_FILE_START){
   fail("New upload");okay_=false;receiving_=false;found_=false;count_=0;tailSize_=0;error_="Rejected";
   if(!authorized()){error_="Unpaired updater";return;}
   if(server_.header("X-HVRH-Role")!=roleName(role_)){error_="Wrong role";return;}
   expectedSha_=server_.header("X-HVRH-SHA256");String length=server_.header("X-HVRH-Size");
   if(expectedSha_.length()!=64||length.length()==0||length.length()>8){error_="Invalid image metadata";return;}
   for(size_t i=0;i<64;i++)if(!isxdigit(expectedSha_[i])){error_="Invalid SHA256";return;}
   for(size_t i=0;i<length.length();i++)if(!isdigit(length[i])){error_="Invalid size";return;}
   expected_=strtoul(length.c_str(),nullptr,10);
   if(expected_<256||expected_>0x140000){error_="Image size outside application partition";return;}
   expectedSha_.toLowerCase();
   if(!Update.begin(expected_,U_FLASH)){error_="No OTA partition or Update.begin failed";return;}
   mbedtls_sha256_init(&sha_);shaActive_=true;mbedtls_sha256_starts(&sha_,0);receiving_=okay_=true;error_="";
  }else if(u.status==UPLOAD_FILE_WRITE&&receiving_&&okay_){
   if(u.currentSize>expected_-count_){fail("Oversized image");return;}
   mbedtls_sha256_update(&sha_,u.buf,u.currentSize);
   for(size_t i=0;i<u.currentSize;i++){
    if(tailSize_==sizeof(tail_)-1){memmove(tail_,tail_+1,--tailSize_);}
    tail_[tailSize_++]=char(u.buf[i]);tail_[tailSize_]=0;
    size_t n=strlen(tag_);if(tailSize_>=n&&!memcmp(tail_+tailSize_-n,tag_,n))found_=true;
   }
   if(Update.write(u.buf,u.currentSize)!=u.currentSize){fail("Flash write failed");return;}count_+=u.currentSize;
  }else if(u.status==UPLOAD_FILE_END&&receiving_){
   uint8_t digest[32];mbedtls_sha256_finish(&sha_,digest);mbedtls_sha256_free(&sha_);shaActive_=false;char hex[65];
   for(int i=0;i<32;i++)snprintf(hex+2*i,3,"%02x",digest[i]);
   if(count_!=expected_||!found_||expectedSha_!=hex){fail("Size, role/board tag or checksum mismatch");return;}
   okay_=Update.end(false);receiving_=false;if(!okay_)error_="ESP image validation failed";
  }else if(u.status==UPLOAD_FILE_ABORTED){fail("Transfer interrupted");}
 }
 public:
 explicit UpdateService(Role role):role_(role){}
 void begin(const char* tag){
  if(started_||!tag){return;}
  tag_=tag;
  const char* headers[]={"X-HVRH-Key","X-HVRH-Role","X-HVRH-SHA256","X-HVRH-Size"};server_.collectHeaders(headers,4);
  server_.on("/api/info",HTTP_GET,[this](){String s="{\"product\":\"HV RH\",\"role\":\"";s+=roleName(role_);s+="\",\"version\":\"";s+=VERSION;s+="\",\"board\":\"EDGEBOX-ESP100\",\"idle\":true,\"motion_locked\":true,\"ota_ready\":";s+=strlen(HVRH_UPDATE_KEY)>=24?"true":"false";s+="}";server_.send(200,"application/json",s);});
  server_.on("/api/update",HTTP_POST,[this](){bool success=authorized()&&okay_&&!receiving_&&count_==expected_&&count_>0;okay_=false;server_.send(success?200:400,"text/plain",success?"Verified; rebooting":error_);if(success){delay(100);ESP.restart();}},[this](){upload();});
  server_.begin();started_=true;
 }
 void tick(){if(started_)server_.handleClient();}
};
}
