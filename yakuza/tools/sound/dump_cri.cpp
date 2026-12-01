// What the package's sound bank holds, and whether it decodes.
//
//   dump_cri <fv2.acb> [fv2.awb]            the cues, the waveforms, and every music stream decoded
//   dump_cri <fv2.acb> <fv2.awb> --wav N F  that stream decoded and written to F as a WAV, to listen to
//   dump_cri <fv2.acb> --cue NAME F         that cue (an effect, a voice) written to F the same way
//
// Reports a stream's length, its loop, its peak and its RMS: a decoder that is wrong does not give 80
// seconds of sound at a sane level with the loop where the header said it would be. Nothing is checked
// against a reference decoder here -- there is none on hand -- so the ear is the last word, which is what
// the WAV is for.
#include "../../src/sound/cri.h"
#include "../../src/sound/hca.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

bool write_wav(const std::string &path, const std::vector<int16_t> &pcm, int channels, int rate)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) return false;
	const uint32_t data_bytes = uint32_t(pcm.size() * sizeof(int16_t));
	const uint32_t rate32 = uint32_t(rate), byte_rate = uint32_t(rate * channels * 2);
	const uint16_t ch16 = uint16_t(channels), align = uint16_t(channels * 2), bits = 16, pcm_tag = 1;
	const uint32_t riff = 36 + data_bytes, fmt_size = 16;
	fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVE", 1, 4, f);
	fwrite("fmt ", 1, 4, f); fwrite(&fmt_size, 4, 1, f);
	fwrite(&pcm_tag, 2, 1, f); fwrite(&ch16, 2, 1, f); fwrite(&rate32, 4, 1, f);
	fwrite(&byte_rate, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
	fwrite("data", 1, 4, f); fwrite(&data_bytes, 4, 1, f);
	fwrite(pcm.data(), 1, data_bytes, f);
	fclose(f);
	return true;
}

void measure(const std::vector<int16_t> &pcm, int &peak, double &rms)
{
	peak = 0;
	double sum = 0;
	for (int16_t s : pcm) {
		const int a = s < 0 ? -int(s) : int(s);
		if (a > peak) peak = a;
		sum += double(s) * double(s);
	}
	rms = pcm.empty() ? 0 : std::sqrt(sum / double(pcm.size()));
}

} // namespace

int main(int argc, char **argv)
{
	if (argc < 2) {
		fprintf(stderr, "usage: dump_cri <fv2.acb> [fv2.awb] [--wav N FILE] [--cue NAME FILE]\n");
		return 2;
	}
	const std::string acb = argv[1];
	std::string awb;
	int wav_stream = -1;
	std::string wav_path, cue_name, cue_path;
	for (int i = 2; i < argc; i++) {
		const std::string a = argv[i];
		if (a == "--wav" && i + 2 < argc) { wav_stream = atoi(argv[i + 1]); wav_path = argv[i + 2]; i += 2; }
		else if (a == "--cue" && i + 2 < argc) { cue_name = argv[i + 1]; cue_path = argv[i + 2]; i += 2; }
		else if (a.rfind("--", 0) != 0 && awb.empty()) awb = a;
	}

	cri::Bank bank;
	std::string error;
	if (!bank.load(acb, awb, error)) { fprintf(stderr, "dump_cri: %s\n", error.c_str()); return 1; }

	printf("%d cues, %d waveforms, %d streams in the archive beside it\n",
	       bank.cue_count(), bank.waveform_count(), bank.stream_count());

	// The twenty pieces of music: cues 0 to 19 on this package, each one a stream of its own.
	int bad = 0;
	for (int cue = 0; cue < bank.cue_count(); cue++) {
		cri::Wave w;
		if (!bank.wave_of_cue(cue, w) || !w.streaming) continue;

		hca::Info info;
		std::vector<int16_t> pcm;
		if (!hca::decode(w.hca, w.size, info, pcm)) {
			printf("  %-18s stream %2d   NOT DECODED: %s\n", bank.cue_name(cue).c_str(), w.waveform, info.why.c_str());
			bad++;
			continue;
		}
		int peak = 0;
		double rms = 0;
		measure(pcm, peak, rms);
		char loop[64] = "no loop";
		if (info.looping)
			snprintf(loop, sizeof loop, "loop %.1f s -> %.1f s", double(info.loop_start) / info.rate,
			         double(info.loop_end) / info.rate);
		printf("  %-18s stream %2d  %6.1f s  %d ch %d Hz  peak %5d  rms %6.0f  %s\n",
		       bank.cue_name(cue).c_str(), w.waveform, double(info.samples) / info.rate, info.channels,
		       info.rate, peak, rms, loop);
		if (peak == 0) { printf("      silence: that is not a piece of music\n"); bad++; }
		if (wav_stream == cue) {
			if (write_wav(wav_path, pcm, info.channels, info.rate)) printf("      written to %s\n", wav_path.c_str());
			else { printf("      could not write %s\n", wav_path.c_str()); bad++; }
		}
	}

	if (!cue_name.empty()) {
		const int cue = bank.cue_by_name(cue_name);
		cri::Wave w;
		hca::Info info;
		std::vector<int16_t> pcm;
		if (cue < 0) { printf("no cue called \"%s\"\n", cue_name.c_str()); bad++; }
		else if (!bank.wave_of_cue(cue, w)) { printf("\"%s\" is cue %d and has no waveform\n", cue_name.c_str(), cue); bad++; }
		else if (!hca::decode(w.hca, w.size, info, pcm)) { printf("\"%s\": %s\n", cue_name.c_str(), info.why.c_str()); bad++; }
		else {
			int peak = 0;
			double rms = 0;
			measure(pcm, peak, rms);
			printf("\"%s\": cue %d, waveform %d, %s, %.2f s, %d ch %d Hz, peak %d, rms %.0f\n",
			       cue_name.c_str(), cue, w.waveform, w.streaming ? "a stream" : "in the .acb's own archive",
			       double(info.samples) / info.rate, info.channels, info.rate, peak, rms);
			if (write_wav(cue_path, pcm, info.channels, info.rate)) printf("  written to %s\n", cue_path.c_str());
			else { printf("  could not write %s\n", cue_path.c_str()); bad++; }
		}
	}

	printf(bad ? "\n%d of them went wrong\n" : "\nall good\n", bad);
	return bad ? 1 : 0;
}
