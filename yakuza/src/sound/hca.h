// CRI HCA to 16-bit PCM, through clHCA (third_party/clhca, vgmstream's decoder).
//
// This layer is the one written for Virtua Fighter 5 FS's host (criware/hca_son.cpp) brought over and
// made to speak this repository's language. The two traps in clHCA's contract that cost that work an
// evening are kept with it, because they are not written anywhere else:
//
//  1. clHCA_DecodeBlock RETURNS THE NUMBER OF BITS READ, not 0 on success -- its own header says "0 on
//     success, <0 on failure". A positive value is a success. Testing `!= 0` calls a perfectly decoded
//     block a failure.
//  2. clHCA_ReadSamples16 writes samplesPerBlock * channels values and does not know the size of the
//     buffer it is handed, so that buffer has to be exactly that long.
//
// Every waveform in this package is unencrypted (ciph 0, measured on all 360 of them), so no key is set;
// an encrypted one is refused rather than decoded into noise.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace hca {

struct Info {
	int channels = 0;
	int rate = 0;
	uint32_t samples = 0;      // per channel, after the encoder's delay and padding are cut
	uint32_t blocks = 0;
	bool looping = false;
	uint32_t loop_start = 0;   // in the samples given back, per channel
	uint32_t loop_end = 0;
	bool ok = false;
	std::string why;           // why not, when it is not ok
};

// Decodes the whole stream. `pcm` is given interleaved 16-bit samples. The bytes are not modified: the
// decoder is allowed to write into a frame as it decrypts, so each frame is copied before it is handed
// over.
bool decode(const uint8_t *data, size_t size, Info &info, std::vector<int16_t> &pcm);

} // namespace hca
