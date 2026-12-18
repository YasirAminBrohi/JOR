#include "DuoSound/AudioBuffer.h"
#include "DuoSound/AudioResampler.h"
#include "DuoSound/AudioSynchronizer.h"
#include "DuoSound/Routing.h"
#include <cmath>
#include <iostream>
using namespace duosound;
int main(){AudioBuffer b;b.configure(4,2);const float source[]={1,2,3,4,5,6};if(b.write(source,3)!=3||b.availableFrames()!=3)return 1;float output[6]{};if(b.read(output,3)!=3||output[4]!=5)return 2;if(b.read(output,1)!=0||b.statistics().underrunFrames!=1)return 3;AudioResampler r;r.configure(48000,1,24000,1,8);float ramp[]={0,1,2,3,4,5};float resampled[4]{};if(r.process(ramp,6,resampled,3,1.0)!=3||std::fabs(resampled[1]-2.0f)>0.01f)return 4;AudioSynchronizer sync;sync.setDelayMilliseconds(100);sync.begin(1000);if(sync.consumeInitialSilence(40)!=40||sync.consumeInitialSilence(100)!=60)return 5;DeviceInfo a,bdev;a.id="capture";a.isDefault=true;bdev.id="other";QString error;if(!validateRouting({a,bdev},a.id,error)||!isDirectPlayback(a.id,a.id)||isDirectPlayback(bdev.id,a.id))return 6;if(validateRouting({a,a},a.id,error)||validateRouting({bdev},a.id,error)||validateRouting({a,bdev},{},error))return 7;if(!validateRouting({a,bdev},"virtual",error)||isDirectPlayback(a.id,"virtual"))return 8;std::cout<<"Audio core and routing tests passed\n";return 0;}
