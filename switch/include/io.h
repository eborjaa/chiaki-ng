// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#ifndef CHIAKI_IO_H
#define CHIAKI_IO_H

#include <SDL2/SDL.h>
#include <cstdint>
#include <functional>

#include <glad.h> // glad library (OpenGL loader)

#include <chiaki/session.h>

/*
https://github.com/devkitPro/switch-glad/blob/master/include/glad/glad.h
https://glad.dav1d.de/#profile=core&language=c&specification=gl&api=gl%3D4.3&extensions=GL_EXT_texture_compression_s3tc&extensions=GL_EXT_texture_filter_anisotropic

Language/Generator: C/C++
Specification: gl
APIs: gl=4.3
Profile: core
Extensions:
GL_EXT_texture_compression_s3tc,
GL_EXT_texture_filter_anisotropic
Loader: False
Local files: False
Omit khrplatform: False
Reproducible: False
*/

#ifdef __SWITCH__
#include <switch.h>
#else
#include <iostream>
#endif

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <map>
#include <thread>
#include <vector>

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
}

#include <chiaki/controller.h>
#include <chiaki/log.h>

#include "exception.h"

#define PLANES_COUNT 3
#define SDL_JOYSTICK_COUNT 2

class IO
{
	protected:
		IO();
		static IO * instance;
	private:
		ChiakiLog *log;
		int video_width;
		int video_height;
		bool quit = false;
		static const int MAX_FRAME_COUNT = 3;
		static const int MAX_NV12_PLANE_COUNT = 2;
		GLint m_texture_uniform[MAX_NV12_PLANE_COUNT];
		// opengl reader writer
		std::mutex mtx;
		// default nintendo switch res
    AVBufferRef *hw_device_ctx = nullptr;
		int screen_width = 1280;
		int screen_height = 720;
		const AVCodec *codec = nullptr;
		AVCodecContext *codec_context = nullptr;
		AVFrame **frames = nullptr;
		uintptr_t origin_ptr[MAX_FRAME_COUNT][MAX_NV12_PLANE_COUNT];
		// Frame queue. The decoder fills a buffer from free_frames and publishes
		// it; the draw thread takes the newest published one and only recycles
		// the buffer it was showing once a replacement exists. Without this the
		// decoder could overwrite the frame being uploaded (torn / smeared
		// picture) and bursts of frames were either dropped or shown twice.
		std::mutex frame_mtx;
		int free_frames[MAX_FRAME_COUNT] = {};
		int free_count = 0;
		int ready_frames[MAX_FRAME_COUNT] = {};
		int ready_head = 0;
		int ready_count = 0;
		int display_frame = -1;
		// consecutive draws that found more than one frame waiting
		int backlog_draws = 0;
		static const int BACKLOG_DRAWS_MAX = 30; // ~0.5 s at 60 Hz
		void ResetFrameQueue();
		int AcquireFrame();   // decoder thread; -1 if no buffer is free
		void PublishFrame(int idx); // decoder thread
		int TakeNextFrame();  // draw thread; -1 when nothing new arrived
		AVFrame *tmp_frame = nullptr;
		SDL_AudioDeviceID sdl_audio_device_id = 0;
		SDL_Event sdl_event;
		SDL_Joystick *sdl_joystick_ptr[SDL_JOYSTICK_COUNT] = {0};
		SDL_Haptic *sdl_haptic_ptr[2];
#ifdef __SWITCH__
		PadState pad;
		HidSixAxisSensorHandle sixaxis_handles[4];
		HidVibrationDeviceHandle vibration_handles[2][2];
#endif
		GLuint vao = 0;
		GLuint vbo = 0;
		GLuint tex[PLANES_COUNT] = {};
		GLuint pbo[PLANES_COUNT] = {};
		GLuint vert = 0;
		GLuint frag = 0;
		GLuint prog = 0;
		bool InitOpenGl();
		bool InitOpenGlTextures();
		bool InitOpenGlTX1Textures();
		bool InitOpenGlShader();
		void OpenGlDraw();
#ifdef DEBUG_OPENGL
		void CheckGLError(const char *func, const char *file, int line);
		void DumpShaderError(GLuint prog, const char *func, const char *file, int line);
		void DumpProgramError(GLuint prog, const char *func, const char *file, int line);
#endif
		GLuint CreateAndCompileShader(GLenum type, const char *source);
		void SetOpenGlYUVPixels(AVFrame *frame);
		void SetOpenGlNV12Pixels(AVFrame *frame);
		bool ReadGameKeys(SDL_Event *event, ChiakiControllerState *state);
		bool ReadGameTouchScreen(ChiakiControllerState *state, std::map<uint32_t, int8_t> *finger_id_touch_id);
		bool ReadGameSixAxis(ChiakiControllerState *state);

		// Decoding runs on its own thread. chiaki calls VideoCB from the thread
		// that also reads the network socket; decoding there (~12 ms per 1080p
		// frame) left the socket unread long enough for bursts to overflow it.
		struct DecodeJob
		{
			std::vector<uint8_t> data;
			int32_t frames_lost;
			bool recovered;
		};
		static const size_t DECODE_QUEUE_MAX = 8;
		std::thread decode_thread;
		std::mutex decode_mtx;
		std::condition_variable decode_cv;
		std::deque<DecodeJob> decode_queue;
		bool decode_stop = false;
		std::atomic<bool> decode_failed{false};
		// how VideoCB handles a frame: no decode thread yet (decode inline),
		// queue it for the thread, or drop it once StopDecoder ran (the
		// session is ending, e.g. the user left the app mid-stream)
		enum { DECODE_INLINE, DECODE_THREAD, DECODE_STOPPED };
		std::atomic<int> decode_mode{DECODE_INLINE};
		void DecodeThreadFunc();
		bool DecodeFrame(uint8_t *buf, size_t buf_size, int32_t frames_lost, bool frame_recovered);
	public:
		// singleton configuration
		IO(const IO&) = delete;
		void operator=(const IO&) = delete;
		static IO * GetInstance();
		// steady-clock ms of the last decoded video frame (0 = none yet)
		static uint64_t LastVideoMs();
		int HapticBase = 400;

		~IO();
		bool isFirst = true;
		void SetMesaConfig();
		bool VideoCB(uint8_t *buf, size_t buf_size, int32_t frames_lost, bool frame_recovered, void *user);
		void InitAudioCB(unsigned int channels, unsigned int rate);
		void AudioCB(int16_t *buf, size_t samples_count);
		bool InitVideo(int video_width, int video_height, int screen_width, int screen_height);
		bool InitAVCodec(bool is_PS5);
		bool FreeVideo();
		// UI thread, GL context current: frees the previous session's decoder,
		// frames and GL objects before a new session allocates them again
		void ReleaseSessionVideo();
		// start after InitVideo; stop once the session can no longer call VideoCB
		void StartDecoder();
		void StopDecoder();
		bool InitController();
		bool FreeController();
		bool MainLoop();
		void UpdateControllerState(ChiakiControllerState *state, std::map<uint32_t, int8_t> *finger_id_touch_id);
		void SetRumble(uint8_t left, uint8_t right);
		void SetHapticRumble(uint8_t left, uint8_t right);
		void HapticCB(uint8_t *buf, size_t buf_size);
		void CleanUpHaptic();
};

#endif //CHIAKI_IO_H
