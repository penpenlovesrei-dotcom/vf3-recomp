// HCA to PCM (sound/hca.h). Adapted from Virtua Fighter 5 FS's host (criware/hca_son.cpp), which is
// where clHCA's contract was worked out; the decoder itself is vgmstream's, under third_party/clhca.
#include "hca.h"

#include <cstring>

extern "C" {
#include "../../third_party/clhca/clhca.h"
}

namespace hca {

bool decode(const uint8_t *data, size_t size, Info &info, std::vector<int16_t> &pcm)
{
	info = Info();
	pcm.clear();
	if (!data || size < 8) { info.why = "no bytes, or too few to be a header"; return false; }

	const int header = clHCA_isOurFile(data, 8);
	if (header <= 0 || size_t(header) > size) { info.why = "clHCA says these are not HCA bytes"; return false; }

	clHCA *h = clHCA_new();
	if (!h) { info.why = "clHCA_new gave nothing"; return false; }

	// The header is copied: the archive's bytes are not ours to write in.
	std::vector<uint8_t> head(data, data + header);
	if (clHCA_DecodeHeader(h, head.data(), unsigned(header)) != 0) {
		clHCA_delete(h);
		info.why = "clHCA refused the header";
		return false;
	}

	clHCA_stInfo st;
	memset(&st, 0, sizeof st);
	if (clHCA_getInfo(h, &st) != 0) { clHCA_delete(h); info.why = "clHCA_getInfo failed"; return false; }

	info.channels = int(st.channelCount);
	info.rate = int(st.samplingRate);
	info.blocks = st.blockCount;
	info.looping = st.loopEnabled != 0;

	if (info.channels <= 0 || info.channels > 8 || info.rate <= 0 || st.blockSize == 0 || st.samplesPerBlock == 0) {
		clHCA_delete(h);
		info.why = "HCA parameters outside what this can play";
		return false;
	}
	if (st.encryptionEnabled) {
		clHCA_delete(h);
		info.why = "the stream is encrypted, and no key was measured for this package";
		return false;
	}

	// However many blocks actually fit in the bytes given, not the count the header claims: the archive
	// entry's length is what bounds this.
	unsigned n = unsigned((size - size_t(header)) / st.blockSize);
	if (st.blockCount > 0 && n > st.blockCount) n = st.blockCount;

	std::vector<int16_t> all;
	all.reserve(size_t(n) * st.samplesPerBlock * size_t(info.channels));
	std::vector<uint8_t> frame(st.blockSize);
	std::vector<int16_t> block(size_t(st.samplesPerBlock) * size_t(info.channels));   // exactly this long

	unsigned done = 0;
	for (unsigned i = 0; i < n; i++) {
		memcpy(frame.data(), data + header + size_t(i) * st.blockSize, st.blockSize);
		if (clHCA_DecodeBlock(h, frame.data(), st.blockSize) < 0) {   // a POSITIVE value is a success
			info.why = "clHCA refused a frame; what came before it is kept";
			break;
		}
		clHCA_ReadSamples16(h, block.data());
		all.insert(all.end(), block.begin(), block.end());
		done++;
	}
	clHCA_delete(h);

	if (done == 0) { if (info.why.empty()) info.why = "not one frame decoded"; return false; }

	// Cut the encoder's delay at the head and its padding at the tail: without it the sound starts with
	// 128 samples that are not its own.
	const size_t per_channel = all.size() / size_t(info.channels);
	size_t first = st.encoderDelay, last = per_channel;
	if (st.sampleCount > 0 && size_t(st.sampleCount) + first <= per_channel) last = first + st.sampleCount;
	else if (st.encoderPadding < per_channel) last = per_channel - st.encoderPadding;
	if (first >= last) { first = 0; last = per_channel; }

	pcm.assign(all.begin() + ptrdiff_t(first * size_t(info.channels)),
	           all.begin() + ptrdiff_t(last * size_t(info.channels)));
	info.samples = uint32_t(last - first);

	// The loop bounds count from the start of sampleCount, which is the start of what is given back, so
	// they need no shifting -- only bounding, since a refused frame makes the sound shorter than the
	// header says and a bound past the end would loop on nothing.
	if (info.looping && st.loopEndSample > st.loopStartSample) {
		info.loop_start = st.loopStartSample;
		info.loop_end = st.loopEndSample;
		if (info.loop_end > info.samples) info.loop_end = info.samples;
		if (info.loop_start >= info.loop_end) { info.loop_start = info.loop_end = 0; info.looping = false; }
	} else {
		info.looping = false;
	}

	info.ok = true;
	return true;
}

} // namespace hca
