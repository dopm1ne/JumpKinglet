#pragma once
#if JK_DEV_TOOLS
#include <array>
class CampaignMusic;
namespace diagnostic {
class ReportIo;
// No runtime globals: the caller owns cancellation, report I/O and the mixer.
void runAudioAudit(int campaign,const std::array<unsigned char,64>& zones,CampaignMusic& music,ReportIo& io,bool(*cancel)());
}
#endif
