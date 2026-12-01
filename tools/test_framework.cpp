#include "Protocol.h"
#include "FrameParser.h"
#include <assert.h>
#include <stdio.h>
#include <random>
using namespace hvrh;
int main(){
  uint8_t b[MAX_PACKET];Packet p,q;p.src=Role::Rh;p.dst=1;p.type=Type::Status;p.len=32;
  p.boot=42;p.seq=1;p.token=123;p.id[0]=2;
  size_t n=encode(p,b);assert(n==68 && decode(b,n,q));
  assert(q.boot==42 && q.token==123 && q.src==Role::Rh);
  for(size_t i=0;i<n;i++){b[i]^=1;assert(!decode(b,n,q));b[i]^=1;}
  for(size_t i=0;i<n;i++)assert(!decode(b,i,q));
  Peer peer;assert(!peer.online && !peer.accept(p,10));
  peer.challenge(10,123);assert(peer.accept(p,11) && peer.online);
  assert(!peer.accept(p,12)); // replay cannot refresh liveness
  assert(!peer.expire(2010));assert(peer.expire(2011));
  peer.challenge(2020,456);p.token=456;assert(!peer.accept(p,2021)); // stale sequence
  p.seq=2;assert(peer.accept(p,2022));
  peer.disconnect();assert(!peer.online && !peer.pending);
  peer.challenge(3000,789);p.token=789;p.boot=43;p.seq=1;
  assert(peer.accept(p,3001)); // reboot accepted only via fresh challenge
  peer.challenge(3500,44);p.token=44;p.seq=2;p.id[0]=3;
  assert(!peer.accept(p,3501) && peer.conflict && !peer.online);
  peer.challenge(4000,55);p.id[0]=2;p.token=55;assert(!peer.accept(p,4001));
  Peer wrap;wrap.challenge(0xfffffff0,1);p.token=1;assert(wrap.accept(p,0xfffffff1));
  assert(!wrap.expire(0x10));assert(wrap.expire(0x800));
  assert(newer(0,0xffffffff) && !newer(0xffffffff,0));
  Peer expired;expired.challenge(1,100);p.token=100;assert(!expired.accept(p,2001));
  for(int i=1;i<=2;i++){
    auto c=defaults(Role(i));assert(validConfig(c));uint8_t cfg[CONFIG_BYTES];encodeConfig(c,Role(i),cfg);
    NetConfig out;assert(decodeConfig(cfg,sizeof(cfg),Role(i),out));assert(!memcmp(&c,&out,sizeof(c)));
    assert(!decodeConfig(cfg,sizeof(cfg),Role(i==2?1:2),out));
    cfg[10]^=1;assert(!decodeConfig(cfg,sizeof(cfg),Role(i),out));
  }
  auto bad=defaults(Role::Ctrl);bad.mask[1]=127;assert(!validConfig(bad));
  bad=defaults(Role::Ctrl);bad.ip[2]=bad.ip[3]=0;assert(!validConfig(bad));
  bad=defaults(Role::Ctrl);bad.gateway[0]=10;assert(!validConfig(bad));
  std::mt19937 rng(1);
  for(int i=0;i<100000;i++){for(auto& v:b)v=uint8_t(rng());decode(b,rng()%(MAX_PACKET+1),q);}
  NetConfig parsed;
  assert(parseNetwork("172.20.1.101 255.255.0.0 172.20.1.1",parsed));
  assert(!parseNetwork("172.20.1.4294967397 255.255.0.0 172.20.1.1",parsed));
  assert(!parseNetwork("172.20.1 255.255.0.0 172.20.1.1",parsed));
  assert(!parseNetwork("172.20.1.101 255.255.0.0 172.20.1.1 extra",parsed));
  assert(!parseNetwork("172.20.1.101 255.0.255.0 172.20.1.1",parsed));
  FrameParser stream;assert(encode(p,b));n=encode(p,b);bool received=false;
  stream.feed('?',0,q);for(size_t i=0;i<n;i++)received=stream.feed(b[i],1,q);
  assert(received && q.token==p.token);
  for(size_t i=0;i<10;i++)stream.feed(b[i],2,q);
  received=false;for(size_t i=0;i<n;i++)received=stream.feed(b[i],50,q);
  assert(received); // truncated frame times out, next full frame recovers
  FrameParser fuzz;
  for(int i=0;i<100000;i++)fuzz.feed(uint8_t(rng()),uint32_t(i),q);
  puts("PASS: codec, corruption, truncation, replay, timeout, reboot, conflict, wrap, configuration and 100000 malformed frames");
}
