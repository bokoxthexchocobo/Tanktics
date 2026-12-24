#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
struct WorldAudioClip {int bank,id,rate;std::vector<uint8_t> pcm;};
struct WorldAudioData {std::vector<WorldAudioClip> clips;const WorldAudioClip* find(int bank,int id)const{for(const auto& c:clips)if(c.bank==bank&&c.id==id)return &c;return nullptr;}};
inline WorldAudioData decodeWorldAudio(const std::vector<uint8_t>& b){
 auto word=[&](size_t p){return uint32_t(b[p])|(uint32_t(b[p+1])<<8)|(uint32_t(b[p+2])<<16)|(uint32_t(b[p+3])<<24);};
 if(b.size()<20||b.size()>8*1024*1024||std::memcmp(b.data(),"TNWA",4)||word(4)!=1||word(8)!=5||word(12)!=182)throw std::runtime_error("Invalid world audio header");const size_t body=20+size_t(word(12))*24;if(body>b.size()||word(16)!=b.size()-body)throw std::runtime_error("Invalid world audio length");
 WorldAudioData out;out.clips.reserve(182);size_t expected=0;const int counts[5]={20,21,18,24,99};int bank=0,id=0;
 for(size_t i=0;i<182;i++){const size_t p=20+i*24;const uint32_t group=word(p),sample=word(p+4),rate=word(p+8),offset=word(p+12),length=word(p+16);if(group!=uint32_t(bank)||sample!=uint32_t(id)||rate<3000||rate>48000||offset!=expected||!length||(length&1)||length>b.size()-body-expected||word(p+20))throw std::runtime_error("Invalid world audio record");out.clips.push_back({bank,id,int(rate),std::vector<uint8_t>(b.begin()+body+offset,b.begin()+body+offset+length)});expected+=length;if(++id==counts[bank]){bank++;id=0;}}
 if(body+expected!=b.size()||bank!=5)throw std::runtime_error("Trailing world audio data");return out;
}
inline WorldAudioData loadWorldAudio(const std::string& filename=""){
 const char* base=SDL_GetBasePath();
 if(filename.empty()&&(!base||base[0]=='\0'))throw std::runtime_error("Cannot locate world audio cache");
 const std::string path=filename.empty()?std::string(base)+"world-assets/training1-audio.bin":filename;
 // Read the audio cache in one sized block instead of byte-by-byte istreambuf_iterator iteration.
 std::ifstream f(path,std::ios::binary|std::ios::ate);
 if(!f)throw std::runtime_error("Missing world audio cache; run build-world.ps1");
 const std::streampos endPos=f.tellg();
 if(endPos<0)throw std::runtime_error("Failed to size world audio cache");
 std::vector<uint8_t> bytes(size_t(endPos));
 f.seekg(0,std::ios::beg);
 if(!bytes.empty()&&!f.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))throw std::runtime_error("Failed to read world audio cache");
 return decodeWorldAudio(bytes);
}
class WorldAudio {
 struct Voice {SDL_AudioStream* stream=nullptr;Uint64 ends=0,serial=0;float gain=1;int distance=0;};
 struct Loop {SDL_AudioStream* stream=nullptr;const WorldAudioClip* clip=nullptr;size_t cursor=0;Uint64 submitted=0;float gain=1;int pan=64,rate=0,distance=0;};
 WorldAudioData data;SDL_AudioDeviceID device=0;std::array<Voice,7> voices{};std::array<Loop,8> loops{};Voice response{};std::vector<uint8_t> stereoScratch;int fxVolume=75;Uint64 nextSerial=1;bool audioInitialized=false;
 void warning(const char* action)const{std::cerr<<"World audio "<<action<<": "<<SDL_GetError()<<'\n';}
public:
 WorldAudio()=default;WorldAudio(const WorldAudio&)=delete;WorldAudio& operator=(const WorldAudio&)=delete;~WorldAudio(){close();}
 static float gainFor(int percent){return float(std::clamp(percent,0,100)*127/100)/127.0f;}
 static int settingsVolume(const std::string& filename){std::ifstream f(filename);std::string line;int value=75;while(std::getline(f,line)){if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.rfind("FXVOL=",0)!=0)continue;try{size_t used=0;const auto text=line.substr(6);int n=std::stoi(text,&used);if(used==text.size()&&n>=0&&n<=100)value=n;}catch(...) {}}return value;}
 bool open(WorldAudioData cache,const std::string& settings=""){close();data=std::move(cache);fxVolume=settingsVolume(settings.empty()?std::string(SDL_GetBasePath()?SDL_GetBasePath():"")+"../native-settings.ini":settings);if(!SDL_InitSubSystem(SDL_INIT_AUDIO)){warning("disabled");close();return false;}audioInitialized=true;SDL_AudioSpec output{SDL_AUDIO_S16LE,2,22050};device=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&output);if(!device){warning("disabled");close();return false;}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,22050};std::array<SDL_AudioStream*,16> streams{};size_t next=0;for(auto& voice:voices){voice.stream=SDL_CreateAudioStream(&input,&output);if(!voice.stream){warning("stream creation failed");close();return false;}streams[next++]=voice.stream;}for(auto& loop:loops){loop.stream=SDL_CreateAudioStream(&input,&output);if(!loop.stream){warning("loop stream creation failed");close();return false;}streams[next++]=loop.stream;}response.stream=SDL_CreateAudioStream(&input,&output);if(!response.stream){warning("response stream creation failed");close();return false;}streams[next++]=response.stream;if(!SDL_BindAudioStreams(device,streams.data(),int(streams.size()))||!SDL_ResumeAudioDevice(device)){warning("device setup failed");close();return false;}return true;
 }
 bool openCache(const std::string& settings="",const std::string& filename=""){try{return open(loadWorldAudio(filename),settings);}catch(const std::exception& e){close();std::cerr<<"World audio disabled: "<<e.what()<<'\n';return false;}}
 bool open(){return openCache();}
 void reset(){for(auto& voice:voices){if(voice.stream)SDL_ClearAudioStream(voice.stream);voice.ends=voice.serial=0;}for(int key=0;key<int(loops.size());key++)stopLoop(key);stopResponse();nextSerial=1;}
 void close(){for(auto& voice:voices){if(voice.stream)SDL_DestroyAudioStream(voice.stream);voice={};}for(auto& loop:loops){if(loop.stream)SDL_DestroyAudioStream(loop.stream);loop={};}if(response.stream)SDL_DestroyAudioStream(response.stream);response={};if(device)SDL_CloseAudioDevice(device);device=0;nextSerial=1;data={};stereoScratch.clear();if(audioInitialized)SDL_QuitSubSystem(SDL_INIT_AUDIO);audioInitialized=false;}
 bool ready()const{return device!=0;}bool loaded(int bank,int id)const{return data.find(bank,id)!=nullptr;}size_t clipCount()const{return data.clips.size();}int volume()const{return fxVolume;}
 const WorldAudioClip* clip(int bank,int id)const{return data.find(bank,id);}Uint64 duration(int bank,int id)const{const auto* c=clip(bank,id);return c?Uint64(c->pcm.size())*1000/(2*c->rate):0;}float gain()const{return gainFor(fxVolume);}
 bool setVolume(int percent){fxVolume=std::clamp(percent,0,100);bool ok=true;for(auto& voice:voices)if(voice.stream&&!SDL_SetAudioStreamGain(voice.stream,gainFor(fxVolume)*voice.gain))ok=false;for(auto& loop:loops)if(loop.stream){if(!SDL_SetAudioStreamGain(loop.stream,gainFor(fxVolume)*loop.gain))ok=false;if(!fxVolume&&!SDL_ClearAudioStream(loop.stream))ok=false;}if(response.stream&&!SDL_SetAudioStreamGain(response.stream,gainFor(fxVolume)*response.gain))ok=false;return ok;}
 int queued()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamQueued(v.stream));return total;}
 int available()const{int total=0;for(const auto& v:voices)if(v.stream)total+=std::max(0,SDL_GetAudioStreamAvailable(v.stream));return total;}
 int playing()const{int n=0;for(const auto& v:voices)if(v.stream&&(SDL_GetTicks()<v.ends||SDL_GetAudioStreamQueued(v.stream)>0||SDL_GetAudioStreamAvailable(v.stream)>0))n++;return n;}
 int activeVoices()const{return playing();}int pendingBytes()const{return queued();}
 // 43e000/43e280 use a dedicated fixed-center response channel. Its bounded
 // priority queue belongs to the simulation policy, not this playback backend.
 bool playResponse(int bank,int id,float gain=1.0f,int rateOverride=0){
  const auto* source=data.find(bank,id);const int rate=rateOverride?rateOverride:(source?source->rate:0);if(!device||!response.stream||!source||!std::isfinite(gain)||gain<0||gain>1||rate<1000||rate>48000)return false;
  const size_t stereoBytes=source->pcm.size()*2;if(stereoBytes>size_t((std::numeric_limits<int>::max)()))return false;
  stereoScratch.resize(stereoBytes);for(size_t i=0;i<source->pcm.size()/2;i++){stereoScratch[i*4]=stereoScratch[i*4+2]=source->pcm[i*2];stereoScratch[i*4+1]=stereoScratch[i*4+3]=source->pcm[i*2+1];}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,rate};if(!SDL_ClearAudioStream(response.stream)||!SDL_SetAudioStreamFormat(response.stream,&input,nullptr)||!SDL_SetAudioStreamGain(response.stream,gainFor(fxVolume)*gain)||!SDL_PutAudioStreamData(response.stream,stereoScratch.data(),int(stereoBytes))||!SDL_FlushAudioStream(response.stream)){warning("response playback failed");stopResponse();return false;}
  response.ends=SDL_GetTicks()+Uint64(source->pcm.size())*1000/(2*rate);response.gain=gain;return true;
 }
 void stopResponse(){if(response.stream)SDL_ClearAudioStream(response.stream);response.ends=response.serial=0;}
 int responseQueued()const{return response.stream?std::max(0,SDL_GetAudioStreamQueued(response.stream))+std::max(0,SDL_GetAudioStreamAvailable(response.stream)):0;}
 bool responsePlaying()const{return response.stream&&(SDL_GetTicks()<response.ends||responseQueued()>0);}
 // Eight original persistent sources are independent of the seven transient voices.
 // SDL queue depth, stereo pan and device timing remain portable approximations.
 bool setLoop(int key,int bank,int id,float gain=1.0f,int pan=64,int rateOverride=0,int distance=0){
  const auto* source=data.find(bank,id);const int rate=rateOverride?rateOverride:(source?source->rate:0);
  if(key<0||key>=int(loops.size())||!device||!source||source->pcm.empty()||(source->pcm.size()&1)||!std::isfinite(gain)||gain<0||gain>1||pan<0||pan>127||rate<1000||rate>48000||distance<0)return false;
  auto& loop=loops[key];if(loop.clip!=source){stopLoop(key);SDL_AudioSpec input{SDL_AUDIO_S16LE,2,source->rate};if(!SDL_SetAudioStreamFormat(loop.stream,&input,nullptr)){warning("loop format failed");return false;}loop.clip=source;}
  if(!SDL_SetAudioStreamFrequencyRatio(loop.stream,float(rate)/source->rate)||!SDL_SetAudioStreamGain(loop.stream,gainFor(fxVolume)*gain)){warning("loop update failed");stopLoop(key);return false;}
  loop.gain=gain;loop.pan=pan;loop.rate=rate;loop.distance=distance;if(!gain||!fxVolume)SDL_ClearAudioStream(loop.stream);return true;
 }
 void stopLoop(int key){if(key<0||key>=int(loops.size()))return;auto& loop=loops[key];auto* stream=loop.stream;if(stream)SDL_ClearAudioStream(stream);loop={};loop.stream=stream;}
 int activeLoops()const{int count=0;for(const auto& loop:loops)if(loop.clip&&fxVolume&&loop.gain>0)count++;return count;}
 int loopQueued()const{int total=0;for(const auto& loop:loops)if(loop.stream)total+=std::max(0,SDL_GetAudioStreamQueued(loop.stream))+std::max(0,SDL_GetAudioStreamAvailable(loop.stream));return total;}
 int loopRate(int key)const{return key>=0&&key<int(loops.size())?loops[key].rate:0;}
 size_t loopCursor(int key)const{return key>=0&&key<int(loops.size())?loops[key].cursor:0;}
 Uint64 loopSubmitted(int key)const{return key>=0&&key<int(loops.size())?loops[key].submitted:0;}
 int loopPan(int key)const{return key>=0&&key<int(loops.size())?loops[key].pan:64;}
 float loopGain(int key)const{return key>=0&&key<int(loops.size())?loops[key].gain:0;}
 void pumpLoops(){
  if(!device||!fxVolume)return;for(int key=0;key<int(loops.size());key++){auto& loop=loops[key];if(!loop.clip||loop.gain<=0)continue;
   // Refill roughly 80ms in at most five 20ms chunks. Never flush a continuous
   // source. Available output is converted to equivalent source-frame bytes.
   const int target=std::max(4,int(std::ceil(loop.rate*.08))*4),frames=std::max(1,int(std::ceil(loop.rate*.02)));const size_t sourceFrames=loop.clip->pcm.size()/2;
   for(int chunk=0;chunk<5;chunk++){int available=SDL_GetAudioStreamAvailable(loop.stream),queued=SDL_GetAudioStreamQueued(loop.stream);if(queued<0||available<0){warning("loop queue failed");stopLoop(key);break;}
    // Convert both queued (source->rate) and available (22050 Hz) bytes into loop.rate bytes.
    const double pending=double(queued)*(double(loop.rate)/double(loop.clip->rate))+double(available)*double(loop.rate)/22050.0;if(pending>=target)break;
    const float left=std::min(1.0f,float(127-loop.pan)/63.0f),right=std::min(1.0f,float(loop.pan)/64.0f);const size_t chunkBytes=size_t(frames)*4;stereoScratch.resize(chunkBytes);size_t cursor=loop.cursor;
    for(int i=0;i<frames;i++){const size_t at=cursor*2;int sample=int16_t(uint16_t(loop.clip->pcm[at])|(uint16_t(loop.clip->pcm[at+1])<<8));const int16_t l=int16_t(std::trunc(sample*left)),r=int16_t(std::trunc(sample*right));stereoScratch[size_t(i)*4]=uint8_t(l);stereoScratch[size_t(i)*4+1]=uint8_t(uint16_t(l)>>8);stereoScratch[size_t(i)*4+2]=uint8_t(r);stereoScratch[size_t(i)*4+3]=uint8_t(uint16_t(r)>>8);cursor=(cursor+1)%sourceFrames;}
    if(!SDL_PutAudioStreamData(loop.stream,stereoScratch.data(),int(chunkBytes))){warning("loop playback failed");stopLoop(key);break;}loop.cursor=cursor;loop.submitted+=frames;
   }
  }
 }
 bool play(int bank,int id,float gain=1.0f,int pan=64,int rateOverride=0,int distance=0){const auto* clip=data.find(bank,id);const int rate=rateOverride?rateOverride:(clip?clip->rate:0);if(!device||!clip||!std::isfinite(gain)||gain<0||gain>1||pan<0||pan>127||rate<1000||rate>48000||distance<0)return false;Voice* selected=nullptr;const Uint64 now=SDL_GetTicks();for(auto& v:voices)if(now>=v.ends&&SDL_GetAudioStreamQueued(v.stream)<=0&&SDL_GetAudioStreamAvailable(v.stream)<=0){selected=&v;break;}
  // 0x406e15: seven voices, first idle; otherwise replace the farthest only
  // when this request is at least as near. SDL/clock idle status approximates
  // the original Miles playing-state query; equal-distance replacement stays.
  if(!selected){selected=&*std::max_element(voices.begin(),voices.end(),[](const Voice& a,const Voice& b){return a.distance<b.distance;});if(distance>selected->distance)return false;}
  // Original data remains mono. This portable stereo pan law approximates
  // Miles pan64=center; it does not assert matching Miles channel gain curves.
  const float left=std::min(1.0f,float(127-pan)/63.0f),right=std::min(1.0f,float(pan)/64.0f);const size_t stereoBytes=clip->pcm.size()*2;if(stereoBytes>size_t((std::numeric_limits<int>::max)()))return false;
  stereoScratch.resize(stereoBytes);for(size_t i=0;i<clip->pcm.size()/2;i++){const int sample=int16_t(uint16_t(clip->pcm[i*2])|(uint16_t(clip->pcm[i*2+1])<<8));const int16_t l=int16_t(std::trunc(sample*left)),r=int16_t(std::trunc(sample*right));stereoScratch[i*4]=uint8_t(l);stereoScratch[i*4+1]=uint8_t(uint16_t(l)>>8);stereoScratch[i*4+2]=uint8_t(r);stereoScratch[i*4+3]=uint8_t(uint16_t(r)>>8);}
  SDL_AudioSpec input{SDL_AUDIO_S16LE,2,rate};auto* stream=selected->stream;
  // Reset voice metadata before mutating stream so any failure leaves the voice cleanly idle.
  selected->ends=0;selected->serial=0;selected->distance=0;
  if(!SDL_ClearAudioStream(stream)||!SDL_SetAudioStreamFormat(stream,&input,nullptr)||!SDL_SetAudioStreamGain(stream,gainFor(fxVolume)*gain)||!SDL_PutAudioStreamData(stream,stereoScratch.data(),int(stereoBytes))||!SDL_FlushAudioStream(stream)){warning("playback failed");return false;}
  selected->ends=now+Uint64(clip->pcm.size())*1000/(2*rate);selected->serial=nextSerial++;selected->gain=gain;selected->distance=distance;return true;
 }
};
