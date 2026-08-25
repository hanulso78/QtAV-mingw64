/******************************************************************************
    QtAV:  Multimedia framework based on Qt and FFmpeg
	solve the version problem and diffirent api in FFmpeg and libav
    Copyright (C) 2012-2018 Wang Bin <wbsecg1@gmail.com>

*   This file is part of QtAV

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public
    License along with this library; if not, write to the Free Software
    Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
******************************************************************************/
#ifndef QTAV_COMPAT_H
#define QTAV_COMPAT_H

/*!
  NOTE: include this at last
 */
#define QTAV_USE_FFMPEG(MODULE) (MODULE##_VERSION_MICRO >= 100)
#define QTAV_USE_LIBAV(MODULE)  !QTAV_USE_FFMPEG(MODULE)
#define FFMPEG_MODULE_CHECK(MODULE, MAJOR, MINOR, MICRO) \
    (QTAV_USE_FFMPEG(MODULE) && MODULE##_VERSION_INT >= AV_VERSION_INT(MAJOR, MINOR, MICRO))
#define LIBAV_MODULE_CHECK(MODULE, MAJOR, MINOR, MICRO) \
    (QTAV_USE_LIBAV(MODULE) && MODULE##_VERSION_INT >= AV_VERSION_INT(MAJOR, MINOR, MICRO))
#define AV_MODULE_CHECK(MODULE, MAJOR, MINOR, MICRO, MINOR2, MICRO2) \
    (LIBAV_MODULE_CHECK(MODULE, MAJOR, MINOR, MICRO) || FFMPEG_MODULE_CHECK(MODULE, MAJOR, MINOR2, MICRO2))
/// example: AV_ENSURE(avcodec_close(avctx), false) will print error and return false if failed. AV_WARN just prints error.
#define AV_ENSURE_OK(FUNC, ...) AV_RUN_CHECK(FUNC, return, __VA_ARGS__)
#define AV_ENSURE(FUNC, ...) AV_RUN_CHECK(FUNC, return, __VA_ARGS__)
#define AV_WARN(FUNC) AV_RUN_CHECK(FUNC, void)

#include "QtAV/QtAV_Global.h"
#ifdef __cplusplus
extern "C"
{
/*UINT64_C: C99 math features, need -D__STDC_CONSTANT_MACROS in CXXFLAGS*/
#endif /*__cplusplus*/
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/avstring.h>
#include <libavutil/dict.h>
#include <libavutil/imgutils.h>
#include <libavutil/log.h>
#include <libavutil/mathematics.h> //AV_ROUND_UP, av_rescale_rnd for libav
#include <libavutil/cpu.h>
#include <libavutil/error.h>
#include <libavutil/opt.h>
#include <libavutil/parseutils.h>
#include <libavutil/pixdesc.h>
#include <libavutil/avstring.h>
#include <libavfilter/version.h>

#define AVCODEC_STATIC_REGISTER FFMPEG_MODULE_CHECK(LIBAVCODEC, 58, 10, 100)
#define AVFORMAT_STATIC_REGISTER FFMPEG_MODULE_CHECK(LIBAVFORMAT, 58, 9, 100)

#if !FFMPEG_MODULE_CHECK(LIBAVUTIL, 51, 73, 101)
#include <libavutil/channel_layout.h>
#endif

/* TODO: how to check whether we have swresample or not? how to check avresample?*/
#include <libavutil/samplefmt.h>
#if QTAV_HAVE(SWRESAMPLE)
#include <libswresample/swresample.h>
#ifndef LIBSWRESAMPLE_VERSION_INT //ffmpeg 0.9, swr 0.5
#define LIBSWRESAMPLE_VERSION_INT AV_VERSION_INT(LIBSWRESAMPLE_VERSION_MAJOR, LIBSWRESAMPLE_VERSION_MINOR, LIBSWRESAMPLE_VERSION_MICRO)
#endif //LIBSWRESAMPLE_VERSION_INT
//ffmpeg >= 0.11.x. swr0.6.100: ffmpeg-0.10.x
#define HAVE_SWR_GET_DELAY (LIBSWRESAMPLE_VERSION_INT > AV_VERSION_INT(0, 6, 100))
#endif //QTAV_HAVE(SWRESAMPLE)
#if QTAV_HAVE(AVRESAMPLE)
#include <libavresample/avresample.h>
#endif //QTAV_HAVE(AVRESAMPLE)

#if QTAV_HAVE(AVFILTER)
#if LIBAVFILTER_VERSION_INT < AV_VERSION_INT(3,8,0)
#include <libavfilter/avfiltergraph.h> /*code is here for old version*/
#else
#include <libavfilter/avfilter.h>
#endif
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#endif //QTAV_HAVE(AVFILTER)

#if QTAV_HAVE(AVDEVICE)
#include <libavdevice/avdevice.h>
#endif

#ifdef __cplusplus
}
#endif /*__cplusplus*/

/*!
 * Guide to uniform the api for different FFmpeg version(or other libraries)
 * We use the existing old api to simulater .
 * 1. The old version does not have this api: Just add it.
 * 2. The old version has similar api: Try using macro.
 * e.g. the old is bool my_play(char* data, size_t size)
 *      the new is bool my_play2(const ByteArray& data)
 * change:
 *    #define my_play2(data) my_play(data.data(), data.size());
 *
 * 3. The old version api is conflicted with the latest's. We can redefine the api
 * e.g. the old is bool my_play(char* data, size_t size)
 *      the new is bool my_play(const ByteArray& data)
 * change:
 *    typedef bool (*my_play_t)(const ByteArray&);
 *    static my_play_t my_play_ptr = my_play; //using the existing my_play(char*, size_t)
 *    #define my_play my_play_compat
 *    inline bool my_play_compat(const ByteArray& data)
 *    {
 *        return my_play_ptr(data.data(), data.size());
 *    }
 * 4. conflict macros
 * see av_err2str
 */

#ifndef AV_VERSION_INT
#define AV_VERSION_INT(a, b, c) (a<<16 | b<<8 | c)
#endif /*AV_VERSION_INT*/

void ffmpeg_version_print();

#if !FFMPEG_MODULE_CHECK(LIBAVFORMAT, 56, 4, 101)
int avio_feof(AVIOContext *s);
#endif
#if QTAV_USE_LIBAV(LIBAVFORMAT)
int avformat_alloc_output_context2(AVFormatContext **avctx, AVOutputFormat *oformat, const char *format, const char *filename);
#endif
//TODO: always inline
/* --gnu option of the RVCT compiler also defines __GNUC__ */
#if defined(__GNUC__) && !(defined(__ARMCC__) || defined(__CC_ARM))
#define GCC_VERSION_AT_LEAST(major, minor, patch) \
    (__GNUC__ > major || (__GNUC__ == major && (__GNUC_MINOR__ > minor \
    || (__GNUC_MINOR__ == minor && __GNUC_PATCHLEVEL__ >= patch))))
#else
/* Define this for !GCC compilers, just so we can write things like GCC_VERSION_AT_LEAST(4, 1, 0). */
#define GCC_VERSION_AT_LEAST(major, minor, patch) 0
#endif

//FFmpeg2.0, Libav10 2013-03-08 - Reference counted buffers - lavu 52.19.100/52.8.0, lavc 55.0.100 / 55.0.0, lavf 55.0.100 / 55.0.0, lavd 54.4.100 / 54.0.0, lavfi 3.5.0
#define QTAV_HAVE_AVBUFREF AV_MODULE_CHECK(LIBAVUTIL, 52, 8, 0, 19, 100)

#if defined(_MSC_VER) || !defined(av_err2str) || (GCC_VERSION_AT_LEAST(4, 7, 0) && __cplusplus)
#ifdef av_err2str
#undef av_err2str
/*#define av_make_error_string qtav_make_error_string*/
#else
/**
 * Fill the provided buffer with a string containing an error string
 * corresponding to the AVERROR code errnum.
 *
 * @param errbuf         a buffer
 * @param errbuf_size    size in bytes of errbuf
 * @param errnum         error code to describe
 * @return the buffer in input, filled with the error description
 * @see av_strerror()
 */
static av_always_inline char *av_make_error_string(char *errbuf, size_t errbuf_size, int errnum)
{
	av_strerror(errnum, errbuf, errbuf_size);
	return errbuf;
}
#endif /*av_err2str*/

#define AV_ERROR_MAX_STRING_SIZE 64
#ifdef QT_CORE_LIB
#include <QtCore/QSharedPointer>
#define av_err2str(e) av_err2str_qsp(e).data()
av_always_inline QSharedPointer<char> av_err2str_qsp(int errnum)
{
    QSharedPointer<char> str((char*)calloc(AV_ERROR_MAX_STRING_SIZE, 1), ::free);
    av_strerror(errnum, str.data(), AV_ERROR_MAX_STRING_SIZE);
    return str;
}
#else
av_always_inline char* av_err2str(int errnum)
{
    static char str[AV_ERROR_MAX_STRING_SIZE];
    memset(str, 0, sizeof(str));
    return av_make_error_string(str, AV_ERROR_MAX_STRING_SIZE, errnum);
}
#endif /* QT_CORE_LIB */
#endif /*!defined(av_err2str) || GCC_VERSION_AT_LEAST(4, 7, 2)*/

#if (LIBAVCODEC_VERSION_INT <= AV_VERSION_INT(52,23,0))
#define avcodec_decode_audio3(avctx, samples, frame_size_ptr, avpkt) \
    avcodec_decode_audio2(avctx, samples, frame_size_ptr, (*avpkt).data, (*avpkt).size);

#endif /*AV_VERSION_INT(52,23,0)*/

#if (LIBAVCODEC_VERSION_INT <= AV_VERSION_INT(52,101,0))
#define av_dump_format(...) dump_format(__VA_ARGS__)
#endif /*AV_VERSION_INT(52,101,0)*/

#if QTAV_HAVE(SWRESAMPLE) && (LIBSWRESAMPLE_VERSION_INT <= AV_VERSION_INT(0, 5, 0))
#define swresample_version() LIBSWRESAMPLE_VERSION_INT //we can not know the runtime version, so just use build time version
#define swresample_configuration() "Not available."
#define swresample_license() "Not available."
#endif

#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 32, 0)
int64_t av_get_default_channel_layout(int nb_channels);
#endif
/*
 * mapping avresample to swresample
 * https://github.com/xbmc/xbmc/commit/274679d
 */
#if (QTAV_HAVE(SWR_AVR_MAP) || !QTAV_HAVE(SWRESAMPLE)) && QTAV_HAVE(AVRESAMPLE)
#ifndef SWR_CH_MAX
#ifdef AVRESAMPLE_MAX_CHANNELS
#define SWR_CH_MAX AVRESAMPLE_MAX_CHANNELS
#else
#define SWR_CH_MAX 64
#endif //AVRESAMPLE_MAX_CHANNELS
#endif //SWR_CH_MAX
#define SwrContext AVAudioResampleContext
#define swr_init(ctx) avresample_open(ctx)
//free context and set pointer to null. see swresample
#define swr_free(ctx) \
    if (ctx && *ctx) { \
        avresample_close(*ctx); \
        *ctx = 0; \
    }
#define swr_get_class() avresample_get_class()
#define swr_alloc() avresample_alloc_context()
//#define swr_next_pts()
#define swr_set_compensation() avresample_set_compensation()
#define swr_set_channel_mapping(ctx, map) avresample_set_channel_mapping(ctx, map)
#define swr_set_matrix(ctx, matrix, stride) avresample_set_matrix(ctx, matrix, stride)
//#define swr_drop_output(ctx, count)
//#define swr_inject_silence(ctx, count)
#define swr_get_delay(ctx, ...) avresample_get_delay(ctx)
#if LIBAVRESAMPLE_VERSION_INT >= AV_VERSION_INT(1, 0, 0) //ffmpeg >= 1.1
#define swr_convert(ctx, out, out_count, in, in_count) \
    avresample_convert(ctx, out, 0, out_count, const_cast<uint8_t**>(in), 0, in_count)
#else
#define swr_convert(ctx, out, out_count, in, in_count) \
    avresample_convert(ctx, (void**)out, 0, out_count, (void**)in, 0, in_count)
#define HAVE_SWR_GET_DELAY 1
#define swr_get_delay(ctx, ...) avresample_get_delay(ctx)
#endif
struct SwrContext *swr_alloc_set_opts(struct SwrContext *s, int64_t out_ch_layout, enum AVSampleFormat out_sample_fmt, int out_sample_rate, int64_t in_ch_layout, enum AVSampleFormat in_sample_fmt, int in_sample_rate, int log_offset, void *log_ctx);
#define swresample_version() avresample_version()
#define swresample_configuration() avresample_configuration()
#define swresample_license() avresample_license()
#endif //MAP_SWR_AVR


/* For FFmpeg < 2.0
 * FF_API_PIX_FMT macro?
 * 51.42.0: PIX_FMT_* -> AV_PIX_FMT_*, PixelFormat -> AVPixelFormat
 * so I introduce QTAV_PIX_FMT_C(X) for internal use
 * FFmpeg n1.1 AVPixelFormat
 */
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(52, 13, 100) //(51, 42, 0)
typedef enum PixelFormat AVPixelFormat; // so we must avoid using  enum AVPixelFormat
#define QTAV_PIX_FMT_C(X) PIX_FMT_##X
#else //FFmpeg >= 2.0
typedef enum AVPixelFormat AVPixelFormat;
#define QTAV_PIX_FMT_C(X) AV_PIX_FMT_##X
#endif //AV_VERSION_INT(51, 42, 0)
// FF_API_PIX_FMT
#ifdef PixelFormat
#undef PixelFormat
#endif

// AV_PIX_FMT_FLAG_XXX was PIX_FMT_XXX before FFmpeg 2.0
// AV_PIX_FMT_FLAG_ALPHA was added at 52.2.0. but version.h not changed
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(52, 2, 1) //git cbe5a60c9d495df0fb4775b064f06719b70b9952
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 22, 1) //git 38d553322891c8e47182f05199d19888422167dc
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 19, 0) //git 6b0768e2021b90215a2ab55ed427bce91d148148
#define PIX_FMT_PLANAR   16 ///< At least one pixel component is not in the first data plane
#define PIX_FMT_RGB      32 ///< The pixel format contains RGB-like data (as opposed to YUV/grayscale)
#endif //AV_VERSION_INT(51, 19, 0)
#define PIX_FMT_PSEUDOPAL 64  //why not defined in FFmpeg 0.9 lavu51.32.0 but git log says 51.22.1 defined it?
#endif //AV_VERSION_INT(51, 22, 1)
#define PIX_FMT_ALPHA   128 ///< The pixel format has an alpha channel
#endif //AV_VERSION_INT(52, 2, 1)

#ifndef PIX_FMT_PLANAR
#define PIX_FMT_PLANAR 16
#endif //PIX_FMT_PLANAR
#ifndef PIX_FMT_RGB
#define PIX_FMT_RGB 32
#endif //PIX_FMT_RGB
#ifndef PIX_FMT_PSEUDOPAL
#define PIX_FMT_PSEUDOPAL 64
#endif //PIX_FMT_PSEUDOPAL
#ifndef PIX_FMT_ALPHA
#define PIX_FMT_ALPHA 128
#endif //PIX_FMT_ALPHA

/*
 * rename PIX_FMT_* flags to AV_PIX_FMT_FLAG_*. git e6c4ac7b5f038be56dfbb0171f5dd0cb850d9b28
 */
//#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(52, 11, 0)
#ifndef AV_PIX_FMT_FLAG_BE
#define AV_PIX_FMT_FLAG_BE           PIX_FMT_BE
#define AV_PIX_FMT_FLAG_PAL          PIX_FMT_PAL
#define AV_PIX_FMT_FLAG_BITSTREAM    PIX_FMT_BITSTREAM
#define AV_PIX_FMT_FLAG_HWACCEL      PIX_FMT_HWACCEL

// FFmpeg >=  0.9, libav >= 0.8.8(51,22,1)
#define AV_PIX_FMT_FLAG_PLANAR       PIX_FMT_PLANAR
#define AV_PIX_FMT_FLAG_RGB          PIX_FMT_RGB

// FFmpeg >= 1.0, libav >= 9.7
#define AV_PIX_FMT_FLAG_PSEUDOPAL    PIX_FMT_PSEUDOPAL
// FFmpeg >= 1.1, libav >= 9.7
#define AV_PIX_FMT_FLAG_ALPHA        PIX_FMT_ALPHA
#endif //AV_PIX_FMT_FLAG_BE
//#endif //AV_VERSION_INT(52, 11, 0)
// FFmpeg >= 1.1, but use internal av_pix_fmt_descriptors. FFmpeg < 1.1 has extern av_pix_fmt_descriptors
// used by av_pix_fmt_count_planes
#if !AV_MODULE_CHECK(LIBAVUTIL, 52, 3, 0, 13, 100)
const AVPixFmtDescriptor *av_pix_fmt_desc_get(AVPixelFormat pix_fmt);
const AVPixFmtDescriptor *av_pix_fmt_desc_next(const AVPixFmtDescriptor *prev);
AVPixelFormat av_pix_fmt_desc_get_id(const AVPixFmtDescriptor *desc);
#endif // !AV_MODULE_CHECK(LIBAVUTIL, 52, 3, 0, 13, 100)
#if !FFMPEG_MODULE_CHECK(LIBAVUTIL, 52, 48, 101) // since ffmpeg2.1, libavutil53.16.0 (FF_API_AVFRAME_COLORSPACE), git 8c02adc
enum AVColorSpace av_frame_get_colorspace(const AVFrame *frame);
enum AVColorRange av_frame_get_color_range(const AVFrame *frame);
#endif
/*
 * lavu 52.9.0 git 2c328a907978b61949fd20f7c991803174337855
 * FFmpeg >= 2.0.
 */
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(52, 38, 100)
int av_pix_fmt_count_planes(AVPixelFormat pix_fmt);
#endif //AV_VERSION_INT(52, 38, 100)

// FFmpeg < 1.0 has no av_samples_copy
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 73, 101)
/**
 * Copy samples from src to dst.
 *
 * @param dst destination array of pointers to data planes
 * @param src source array of pointers to data planes
 * @param dst_offset offset in samples at which the data will be written to dst
 * @param src_offset offset in samples at which the data will be read from src
 * @param nb_samples number of samples to be copied
 * @param nb_channels number of audio channels
 * @param sample_fmt audio sample format
 */
int av_samples_copy(uint8_t **dst, uint8_t * const *src, int dst_offset,
                    int src_offset, int nb_samples, int nb_channels,
                    enum AVSampleFormat sample_fmt);
#endif //AV_VERSION_INT(51, 73, 101)

// < ffmpeg 1.0
//#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(54, 59, 100)
#if AV_MODULE_CHECK(LIBAVCODEC, 54, 25, 0, 51, 100)
#define QTAV_CODEC_ID(X) AV_CODEC_ID_##X
#else
typedef enum CodecID AVCodecID;
#define QTAV_CODEC_ID(X) CODEC_ID_##X
#endif

/* av_frame_alloc
 * since FFmpeg2.0: 2.0.4 avcodec-55.18.102, avutil-52.38.100 (1.2.7 avcodec-54.92.100,avutil-52.18.100)
 * since libav10.0: 10.2 avcodec55.34.1, avutil-53.3.0
 * the same as avcodec_alloc_frame() (deprecated since 2.2). AVFrame was in avcodec.h, now in avutil/frame.h
 */
#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 34, 0, 18, 100)
#define av_frame_alloc() avcodec_alloc_frame()
#if QTAV_USE_LIBAV(LIBAVCODEC) || FFMPEG_MODULE_CHECK(LIBAVCODEC, 54, 59, 100)
#define av_frame_free(f) avcodec_free_frame(f)
#else
#define av_frame_free(f) av_free(f)
#endif
#endif

#if QTAV_USE_LIBAV(LIBAVCODEC)
const char *avcodec_get_name(enum AVCodecID id);
#endif
#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 55, 0, 68, 100)
void av_packet_rescale_ts(AVPacket *pkt, AVRational src_tb, AVRational dst_tb);
#endif
// since libav-11, ffmpeg-2.1
#if !LIBAV_MODULE_CHECK(LIBAVCODEC, 56, 1, 0) && !FFMPEG_MODULE_CHECK(LIBAVCODEC, 55, 39, 100)
int av_packet_copy_props(AVPacket *dst, const AVPacket *src);
#endif
// since libav-10, ffmpeg-2.1
#if !LIBAV_MODULE_CHECK(LIBAVCODEC, 55, 34, 1) && !FFMPEG_MODULE_CHECK(LIBAVCODEC, 55, 39, 100)
void av_packet_free_side_data(AVPacket *pkt);
#endif
//ffmpeg2.1 libav10
#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 34, 1, 39, 101)
int av_packet_ref(AVPacket *dst, const AVPacket *src);
#define av_packet_unref(pkt) av_free_packet(pkt)
#endif

#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 52, 0, 63, 100)
void avcodec_free_context(AVCodecContext **pavctx);
#endif

#if QTAV_HAVE(AVFILTER)
// ffmpeg2.0 2013-07-03 - 838bd73 - lavfi 3.78.100 - avfilter.h
#if QTAV_USE_LIBAV(LIBAVFILTER)
#define avfilter_graph_parse_ptr(pGraph, pFilters, ppInputs, ppOutputs, pLog) avfilter_graph_parse(pGraph, pFilters, *ppInputs, *ppOutputs, pLog)
#elif !FFMPEG_MODULE_CHECK(LIBAVFILTER, 3, 78, 100)
#define avfilter_graph_parse_ptr(pGraph, pFilters, ppInputs, ppOutputs, pLog) avfilter_graph_parse(pGraph, pFilters, ppInputs, ppOutputs, pLog)
#endif //QTAV_USE_LIBAV(LIBAVFILTER)

//ffmpeg1.0 2012-06-12 - c7b9eab / 84b9fbe - lavfi 2.79.100 / 2.22.0 - avfilter.h
#if !AV_MODULE_CHECK(LIBAVFILTER, 2, 22, 0, 79, 100) //FF_API_AVFILTERPAD_PUBLIC
const char *avfilter_pad_get_name(const AVFilterPad *pads, int pad_idx);
enum AVMediaType avfilter_pad_get_type(const AVFilterPad *pads, int pad_idx);
#endif
///ffmpeg1.0 lavfi 2.74.100 / 2.17.0. was in ffmpeg <libavfilter/avcodec.h> in old ffmpeg and now are in avfilter.h and deprecated. declare here to avoid version check
#if QTAV_USE_FFMPEG(LIBAVFILTER)
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */
struct AVFilterBufferRef;
int avfilter_copy_buf_props(AVFrame *dst, const AVFilterBufferRef *src);
#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif
#endif //QTAV_HAVE(AVFILTER)

/* helper functions */
const char *get_codec_long_name(AVCodecID id);

// **이 매핑이 아래 HEVC 대체 정의보다 먼저 와야 한다.** 그 블록은
// FF_PROFILE_HEVC_MAIN 이 없으면 -1 로 박고 AV_CODEC_ID_HEVC 까지 0 으로 만든다 -
// 새 FFmpeg 에서는 이름만 AV_PROFILE_* 로 바뀌었을 뿐 HEVC 는 멀쩡히 있다.
/*
 * 프로파일 이름. FFmpeg 7.0 에서 FF_PROFILE_* 가 AV_PROFILE_* 로 바뀌고
 * 옛 이름이 사라졌다. **이름만 다르고 값은 같다.**
 *
 * QtAV 가 쓰는 것만 옮긴다. 새 이름이 없으면(옛 FFmpeg) 그대로 두므로
 * 예전 빌드도 그대로다.
 */
#if !defined(FF_PROFILE_H264_BASELINE) && defined(AV_PROFILE_H264_BASELINE)
#define FF_PROFILE_H264_BASELINE AV_PROFILE_H264_BASELINE
#endif
#if !defined(FF_PROFILE_H264_CAVLC_444) && defined(AV_PROFILE_H264_CAVLC_444)
#define FF_PROFILE_H264_CAVLC_444 AV_PROFILE_H264_CAVLC_444
#endif
#if !defined(FF_PROFILE_H264_CONSTRAINED_BASELINE) && defined(AV_PROFILE_H264_CONSTRAINED_BASELINE)
#define FF_PROFILE_H264_CONSTRAINED_BASELINE AV_PROFILE_H264_CONSTRAINED_BASELINE
#endif
#if !defined(FF_PROFILE_H264_HIGH) && defined(AV_PROFILE_H264_HIGH)
#define FF_PROFILE_H264_HIGH AV_PROFILE_H264_HIGH
#endif
#if !defined(FF_PROFILE_H264_HIGH_10) && defined(AV_PROFILE_H264_HIGH_10)
#define FF_PROFILE_H264_HIGH_10 AV_PROFILE_H264_HIGH_10
#endif
#if !defined(FF_PROFILE_H264_HIGH_10_INTRA) && defined(AV_PROFILE_H264_HIGH_10_INTRA)
#define FF_PROFILE_H264_HIGH_10_INTRA AV_PROFILE_H264_HIGH_10_INTRA
#endif
#if !defined(FF_PROFILE_H264_HIGH_422) && defined(AV_PROFILE_H264_HIGH_422)
#define FF_PROFILE_H264_HIGH_422 AV_PROFILE_H264_HIGH_422
#endif
#if !defined(FF_PROFILE_H264_HIGH_422_INTRA) && defined(AV_PROFILE_H264_HIGH_422_INTRA)
#define FF_PROFILE_H264_HIGH_422_INTRA AV_PROFILE_H264_HIGH_422_INTRA
#endif
#if !defined(FF_PROFILE_H264_HIGH_444_INTRA) && defined(AV_PROFILE_H264_HIGH_444_INTRA)
#define FF_PROFILE_H264_HIGH_444_INTRA AV_PROFILE_H264_HIGH_444_INTRA
#endif
#if !defined(FF_PROFILE_H264_HIGH_444_PREDICTIVE) && defined(AV_PROFILE_H264_HIGH_444_PREDICTIVE)
#define FF_PROFILE_H264_HIGH_444_PREDICTIVE AV_PROFILE_H264_HIGH_444_PREDICTIVE
#endif
#if !defined(FF_PROFILE_H264_MAIN) && defined(AV_PROFILE_H264_MAIN)
#define FF_PROFILE_H264_MAIN AV_PROFILE_H264_MAIN
#endif
#if !defined(FF_PROFILE_HEVC_MAIN) && defined(AV_PROFILE_HEVC_MAIN)
#define FF_PROFILE_HEVC_MAIN AV_PROFILE_HEVC_MAIN
#endif
#if !defined(FF_PROFILE_HEVC_MAIN_10) && defined(AV_PROFILE_HEVC_MAIN_10)
#define FF_PROFILE_HEVC_MAIN_10 AV_PROFILE_HEVC_MAIN_10
#endif
#if !defined(FF_PROFILE_MPEG2_MAIN) && defined(AV_PROFILE_MPEG2_MAIN)
#define FF_PROFILE_MPEG2_MAIN AV_PROFILE_MPEG2_MAIN
#endif
#if !defined(FF_PROFILE_MPEG2_SIMPLE) && defined(AV_PROFILE_MPEG2_SIMPLE)
#define FF_PROFILE_MPEG2_SIMPLE AV_PROFILE_MPEG2_SIMPLE
#endif
#if !defined(FF_PROFILE_MPEG4_ADVANCED_SIMPLE) && defined(AV_PROFILE_MPEG4_ADVANCED_SIMPLE)
#define FF_PROFILE_MPEG4_ADVANCED_SIMPLE AV_PROFILE_MPEG4_ADVANCED_SIMPLE
#endif
#if !defined(FF_PROFILE_MPEG4_MAIN) && defined(AV_PROFILE_MPEG4_MAIN)
#define FF_PROFILE_MPEG4_MAIN AV_PROFILE_MPEG4_MAIN
#endif
#if !defined(FF_PROFILE_MPEG4_SIMPLE) && defined(AV_PROFILE_MPEG4_SIMPLE)
#define FF_PROFILE_MPEG4_SIMPLE AV_PROFILE_MPEG4_SIMPLE
#endif
#if !defined(FF_PROFILE_UNKNOWN) && defined(AV_PROFILE_UNKNOWN)
#define FF_PROFILE_UNKNOWN AV_PROFILE_UNKNOWN
#endif
#if !defined(FF_PROFILE_VC1_ADVANCED) && defined(AV_PROFILE_VC1_ADVANCED)
#define FF_PROFILE_VC1_ADVANCED AV_PROFILE_VC1_ADVANCED
#endif
#if !defined(FF_PROFILE_VC1_MAIN) && defined(AV_PROFILE_VC1_MAIN)
#define FF_PROFILE_VC1_MAIN AV_PROFILE_VC1_MAIN
#endif
#if !defined(FF_PROFILE_VC1_SIMPLE) && defined(AV_PROFILE_VC1_SIMPLE)
#define FF_PROFILE_VC1_SIMPLE AV_PROFILE_VC1_SIMPLE
#endif
#if !defined(FF_PROFILE_VP9_0) && defined(AV_PROFILE_VP9_0)
#define FF_PROFILE_VP9_0 AV_PROFILE_VP9_0
#endif
#if !defined(FF_PROFILE_VP9_1) && defined(AV_PROFILE_VP9_1)
#define FF_PROFILE_VP9_1 AV_PROFILE_VP9_1
#endif
#if !defined(FF_PROFILE_VP9_2) && defined(AV_PROFILE_VP9_2)
#define FF_PROFILE_VP9_2 AV_PROFILE_VP9_2
#endif
#if !defined(FF_PROFILE_VP9_3) && defined(AV_PROFILE_VP9_3)
#define FF_PROFILE_VP9_3 AV_PROFILE_VP9_3
#endif

// AV_CODEC_ID_H265 is a macro defined as AV_CODEC_ID_HEVC in ffmpeg but not in libav. so we can use FF_PROFILE_HEVC_MAIN to avoid libavcodec version check. (from ffmpeg 2.1)
#ifndef FF_PROFILE_HEVC_MAIN //libav does not define it
#define AV_CODEC_ID_HEVC ((AVCodecID)0) //QTAV_CODEC_ID(NONE)
#define CODEC_ID_HEVC ((AVCodecID)0) //QTAV_CODEC_ID(NONE)
#define FF_PROFILE_HEVC_MAIN -1
#define FF_PROFILE_HEVC_MAIN_10 -1
#endif
#if !FFMPEG_MODULE_CHECK(LIBAVCODEC, 54, 92, 100) && !LIBAV_MODULE_CHECK(LIBAVCODEC, 55, 34, 1) //ffmpeg1.2 libav10
#define AV_CODEC_ID_VP9 ((AVCodecID)0) //QTAV_CODEC_ID(NONE)
#define CODEC_ID_VP9 ((AVCodecID)0) //QTAV_CODEC_ID(NONE)
#endif
#ifndef FF_PROFILE_VP9_0
#define FF_PROFILE_VP9_0 0
#define FF_PROFILE_VP9_1 1
#define FF_PROFILE_VP9_2 2
#define FF_PROFILE_VP9_3 3
#endif

#define AV_RUN_CHECK(FUNC, RETURN, ...) do { \
    int ret = FUNC; \
    if (ret < 0) { \
        char str[AV_ERROR_MAX_STRING_SIZE]; \
        memset(str, 0, sizeof(str)); \
        av_strerror(ret, str, sizeof(str)); \
        av_log(NULL, AV_LOG_WARNING, "Error " #FUNC " @%d " __FILE__ ": (%#x) %s\n", __LINE__, ret, str); \
        RETURN __VA_ARGS__; \
     } } while(0)


/* ---------------------------------------------------------------------------
 * FFmpeg 5.0 ~ 9.0 에서 없어진 것들.
 *
 * QtAV 상류는 FFmpeg 4.x 에서 멈췄다. 그 뒤로 다섯 세대가 지나며 등록 함수,
 * 채널 레이아웃, 열거 API 가 통째로 바뀌었다.
 *
 * **여기에는 뜻이 그대로인 것만 둔다.** 함수 하나가 함수 하나로 갈아끼워지는
 * 것들이다. 구조체 필드가 바뀐 것(AVFrame::channels 등)과 동작까지 달라진 것
 * (avcodec_close, av_init_packet)은 여기서 감추지 않고 부르는 자리에서 고친다 -
 * 매크로로 덮으면 컴파일은 되고 런타임에 조용히 다르게 돈다.
 *
 * 버전으로 가르므로 옛 FFmpeg 빌드는 그대로다.
 */

/* FFmpeg 4.0 에서 이미 아무 일도 안 하던 함수들이고 5.0 에서 사라졌다 */
#if LIBAVCODEC_VERSION_MAJOR >= 59
#define av_register_all()      do {} while (0)
#define avcodec_register_all() do {} while (0)
#endif

#if defined(LIBAVFILTER_VERSION_MAJOR) && LIBAVFILTER_VERSION_MAJOR >= 8
#define avfilter_register_all() do {} while (0)
#endif

/*
 * 열거 API. 하나씩 다음을 묻던 것이 반복자로 바뀌었다(FFmpeg 4.0 deprecated,
 * 5.0 삭제). 부르는 쪽은 "0 을 주면 처음, 앞엣것을 주면 다음" 이므로
 * 반복자를 정적으로 들고 흉내 낸다 - **한 번에 한 순회만 돈다는 전제**다.
 * QtAV 는 코덱 목록을 만들 때만 쓰므로 그 전제가 성립한다.
 */
#if LIBAVCODEC_VERSION_MAJOR >= 59
#ifdef __cplusplus
extern "C" {
#endif
const AVCodec *av_codec_next(const AVCodec *c);
const AVInputFormat *av_iformat_next(const AVInputFormat *f);
#ifdef __cplusplus
}
#endif
#endif

#if defined(LIBAVFILTER_VERSION_MAJOR) && LIBAVFILTER_VERSION_MAJOR >= 8
#ifdef __cplusplus
extern "C" {
#endif
const AVFilter *avfilter_next(const AVFilter *f);
#ifdef __cplusplus
}
#endif
#endif

/*
 * 채널 레이아웃. FFmpeg 7.0 에서 비트마스크(uint64_t)가 AVChannelLayout 구조체로
 * 바뀌면서 헬퍼가 전부 사라졌다. 마스크를 쓰는 QtAV 쪽 코드가 많아서
 * **마스크 <-> 구조체 변환을 여기서 흡수한다.**
 */
#if LIBAVUTIL_VERSION_MAJOR >= 59
#ifdef __cplusplus
extern "C" {
#endif
int64_t av_get_default_channel_layout(int nb_channels);
int av_get_channel_layout_nb_channels(uint64_t channel_layout);
void av_get_channel_layout_string(char *buf, int buf_size, int nb_channels, uint64_t channel_layout);
#ifdef __cplusplus
}
#endif
#endif

/*
 * swr_alloc_set_opts 는 7.0 에서 swr_alloc_set_opts2 로 바뀌었다. 인자 뜻은 같고
 * 채널 레이아웃만 구조체가 됐다. 옛 것은 SwrContext* 를 돌려주고 새 것은
 * 오류 코드를 돌려주므로, 옛 모양으로 감싼다.
 */
#if defined(LIBSWRESAMPLE_VERSION_MAJOR) && LIBSWRESAMPLE_VERSION_MAJOR >= 5
#ifdef __cplusplus
extern "C" {
#endif
struct SwrContext *swr_alloc_set_opts(struct SwrContext *s,
                                      int64_t out_ch_layout, enum AVSampleFormat out_sample_fmt, int out_sample_rate,
                                      int64_t  in_ch_layout, enum AVSampleFormat  in_sample_fmt, int  in_sample_rate,
                                      int log_offset, void *log_ctx);
#ifdef __cplusplus
}
#endif
#endif

/*
 * 디코딩한 프레임 수. 6.1 에서 frame_number(int) 가 frame_num(int64_t) 으로
 * 바뀌고 7.0 에서 옛 이름이 사라졌다. 이름만 다르고 뜻은 같다.
 */
#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(60, 31, 100)
#define QTAV_FRAME_NUM(avctx) ((avctx)->frame_number)
#else
#define QTAV_FRAME_NUM(avctx) ((avctx)->frame_num)
#endif


/*
 * 코덱이 지원하는 값 목록.
 *
 * FFmpeg 7.1 에서 AVCodec 의 배열(sample_fmts, channel_layouts,
 * supported_samplerates, pix_fmts)이 전부 없어지고 avcodec_get_supported_config()
 * 하나로 바뀌었다. 목록의 모양(종류별 종료자로 끝나는 배열)은 그대로라
 * **옛 배열과 같은 포인터를 돌려주도록** 감싼다.
 *
 * 새 API 는 "다 지원하면 NULL" 이다. 옛 배열도 NULL 이면 "모름/제한 없음" 이라
 * 부르는 쪽 판단이 그대로 성립한다.
 *
 * 채널 배치만 모양이 다르다 - 옛것은 마스크 배열, 새것은 AVChannelLayout 배열이다.
 * QtAV 는 첫 번째만 쓰므로 마스크 하나로 돌려준다.
 */
#ifdef __cplusplus
extern "C" {
#endif
const enum AVSampleFormat *qtav_codec_sample_fmts(const AVCodec *codec);
const int *qtav_codec_samplerates(const AVCodec *codec);
const enum AVPixelFormat *qtav_codec_pix_fmts(const AVCodec *codec);
/* 첫 번째로 지원하는 채널 배치를 마스크로. 없거나 제한이 없으면 0 */
int64_t qtav_codec_first_ch_layout(const AVCodec *codec);
#ifdef __cplusplus
}
#endif


/*
 * 채널 배치 읽고 쓰기.
 *
 * FFmpeg 7.0 에서 AVCodecContext / AVFrame 의 channels(int)와
 * channel_layout(uint64_t 마스크)이 AVChannelLayout 구조체 하나로 합쳐졌다.
 * QtAV 안쪽은 마스크로 돌아가므로 **마스크로 읽고 쓰는 모양을 유지한다.**
 *
 * 새 API 에서는 마스크를 넣으면 채널 수가 따라 정해지고, 채널 수를 넣으면
 * 기본 배치가 따라온다. 둘을 따로 넣던 옛 코드가 그대로 돌아간다.
 *
 * 마스크로 표현이 안 되는 배치(앰비소닉, 사용자 지정)는 0 을 준다.
 * 옛 API 도 그랬으므로 부르는 쪽 판단이 안 바뀐다.
 *
 * **배치를 모르는 스트림(order == UNSPEC)은 0 이 아니다.** 채널 수로 기본
 * 배치를 만들어 준다. 옛 FFmpeg 은 avformat_find_stream_info 가 이걸 추측해
 * 채워 줬지만 새 판은 안 채운다(ffmpeg CLI 가 제 쪽에서 "Guessed Channel
 * Layout" 을 찍으며 따로 한다). 0 을 그대로 돌려주면 AudioFormat 이 무효가
 * 되어 디코딩된 프레임이 통째로 버려진다 - 재생은 되는데 소리만 안 난다.
 * AVI 안의 pcm_mulaw 가 이 경우다.
 */
#if LIBAVUTIL_VERSION_MAJOR >= 59
static inline int64_t qtav_ch_layout_mask(const AVChannelLayout *cl)
{
    AVChannelLayout guess;
    int64_t mask;

    if (cl->order == AV_CHANNEL_ORDER_NATIVE)
        return (int64_t)cl->u.mask;
    if (cl->order != AV_CHANNEL_ORDER_UNSPEC || cl->nb_channels <= 0)
        return (int64_t)0;

    memset(&guess, 0, sizeof(guess));
    av_channel_layout_default(&guess, cl->nb_channels);
    mask = guess.order == AV_CHANNEL_ORDER_NATIVE ? (int64_t)guess.u.mask : (int64_t)0;
    av_channel_layout_uninit(&guess);
    return mask;
}

/* 배치를 모르는 오디오 문맥을 열기 전에 채워 둔다. 디코더가 내놓는 프레임이
 * 그 배치를 물려받으므로, 여기서 채워야 프레임 쪽도 성해진다 */
static inline void qtav_fix_ch_layout(AVCodecContext *ctx)
{
    if (!ctx || ctx->codec_type != AVMEDIA_TYPE_AUDIO)
        return;
    if (ctx->ch_layout.order != AV_CHANNEL_ORDER_UNSPEC || ctx->ch_layout.nb_channels <= 0)
        return;
    av_channel_layout_default(&ctx->ch_layout, ctx->ch_layout.nb_channels);
}

#define QTAV_CH_LAYOUT(o) qtav_ch_layout_mask(&(o)->ch_layout)
#define QTAV_NB_CHANNELS(o) ((o)->ch_layout.nb_channels)

#define QTAV_SET_CH_LAYOUT(o, mask) do { \
        av_channel_layout_uninit(&(o)->ch_layout); \
        av_channel_layout_from_mask(&(o)->ch_layout, (uint64_t)(mask)); \
    } while (0)

#define QTAV_SET_NB_CHANNELS(o, n) do { \
        av_channel_layout_uninit(&(o)->ch_layout); \
        av_channel_layout_default(&(o)->ch_layout, (n)); \
    } while (0)
#else
static inline void qtav_fix_ch_layout(AVCodecContext *ctx)
{
    if (!ctx || ctx->codec_type != AVMEDIA_TYPE_AUDIO)
        return;
    if (ctx->channel_layout || ctx->channels <= 0)
        return;
    ctx->channel_layout = av_get_default_channel_layout(ctx->channels);
}

#define QTAV_CH_LAYOUT(o)           ((int64_t)(o)->channel_layout)
#define QTAV_NB_CHANNELS(o)         ((o)->channels)
#define QTAV_SET_CH_LAYOUT(o, mask) do { (o)->channel_layout = (uint64_t)(mask); } while (0)
#define QTAV_SET_NB_CHANNELS(o, n)  do { (o)->channels = (n); } while (0)
#endif


/*
 * 디코딩 한 번.
 *
 * FFmpeg 5.0 에서 avcodec_decode_video2 / _audio4 가 사라지고 넣기(send)와
 * 받기(receive)가 분리됐다. 부르는 쪽 모양은 옛것이 읽기 쉬우므로 그대로 두고
 * 안에서 새 API 로 돌린다.
 *
 * pkt 가 NULL 이면 **비우기(flush)** 다. 옛 API 에서 크기 0 짜리 패킷을 넣던
 * 자리가 여기 해당한다.
 *
 * 돌려주는 값은 옛 규약대로 "먹은 바이트 수" 이고, 새 API 는 패킷을 통째로
 * 먹거나 안 먹거나 둘 중 하나라 pkt->size 또는 0 이다.
 */
#ifdef __cplusplus
extern "C" {
#endif
/*
 * 스택/멤버 AVPacket 을 처음 상태로 만든다.
 *
 * av_init_packet 은 FFmpeg 6.0 에서 사라졌다. av_packet_unref 로 대신할 수
 * 없다 - 그건 **이미 초기화된** 패킷을 놓아주는 함수라, 쓰레기가 든 스택
 * 변수에 부르면 엉뚱한 포인터를 free 한다.
 */
/*
 * 코덱 문맥 복사.
 *
 * avcodec_copy_context 는 FFmpeg 5.0 에서 사라졌다. 대신 AVCodecParameters 를
 * 거쳐 옮긴다 - 그게 상류가 권하는 길이다.
 *
 * **파라미터에 없는 것은 안 따라온다.** 코덱 종류·크기·화소형식·채널 배치·
 * extradata 는 넘어가지만 인코더 설정(비트율 세부, gop 등)은 안 넘어간다.
 * 시간 기준만 따로 옮긴다 - 그게 없으면 pts 가 통째로 어긋난다.
 */
/*
 * 프레임의 색 정보. FFmpeg 이 접근자를 없애고 필드를 열었다.
 */
#if LIBAVUTIL_VERSION_MAJOR >= 55
#define av_frame_get_colorspace(f)  ((f)->colorspace)
#define av_frame_get_color_range(f) ((f)->color_range)
#endif

/*
 * 스트림에 붙은 곁정보(회전 행렬 등).
 *
 * av_stream_get_side_data 는 FFmpeg 7.0 에서 사라지고 곁정보가 codecpar 로
 * 옮겨 갔다. 옛 모양대로 바이트 포인터를 돌려준다.
 */
#ifdef __cplusplus
extern "C" {
#endif
uint8_t *qtav_stream_side_data(const AVStream *st, enum AVPacketSideDataType type, size_t *size);
#ifdef __cplusplus
}
#endif

int qtav_copy_context(AVCodecContext *dst, const AVCodecContext *src);

void qtav_packet_init(AVPacket *pkt);

int qtav_decode_frame(AVCodecContext *avctx, AVFrame *frame, int *got_frame, const AVPacket *pkt);
// 인코딩 한 번. frame 이 NULL 이면 비우기다
int qtav_encode_frame(AVCodecContext *avctx, AVPacket *pkt, const AVFrame *frame, int *got_packet);
#ifdef __cplusplus
}
#endif

/* 패킷 복사. 5.0 에서 av_packet_ref 로 일원화됐다 */
#if LIBAVCODEC_VERSION_MAJOR >= 59
#define av_copy_packet(dst, src) av_packet_ref(dst, src)
#endif

#endif //QTAV_COMPAT_H

#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(56,33,0)
#define AV_CODEC_FLAG_GLOBAL_HEADER CODEC_FLAG_GLOBAL_HEADER
#endif

#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(56,56,100)
#define AV_INPUT_BUFFER_MIN_SIZE FF_MIN_BUFFER_SIZE
#endif

/*
 * FFmpeg 9 에서 아예 없어졌다. 옛 인코딩 API 가 부르는 쪽 버퍼를 받던 시절의
 * 최소 크기라 이제 쓸 데가 없지만, 버퍼 크기의 하한으로 쓰는 자리가 남아 있다.
 * 값은 FFmpeg 이 쓰던 것과 같다.
 */
/*
 * 유사 팔레트(pseudo palette). FFmpeg 5.0 에서 **개념이 통째로 없어졌다** -
 * 그런 화소 형식이 더는 없다.
 *
 * 0 으로 두면 그 플래그를 묻는 자리가 언제나 거짓이 되는데, 그게 맞는 답이다.
 */
/*
 * 움직임 벡터 시각화 플래그. FFmpeg 에서 기능째로 없어졌다(vismv 옵션도 함께).
 *
 * **값을 지어내는 것이 아니라 옛 값을 그대로 둔다.** QtAV 의 공개 enum
 * (VideoDecoderFFmpeg::MotionVectorVisFlag)이 이 값을 그대로 노출하므로,
 * 0 으로 바꾸면 이미 이 API 를 쓰는 코드의 뜻이 달라진다.
 *
 * 그린다는 뜻은 이제 없다 - vismv 옵션을 넣어 봐야 lavc 가 모르는 이름이라
 * 조용히 무시된다.
 */
#ifndef FF_DEBUG_VIS_MV_P_FOR
#define FF_DEBUG_VIS_MV_P_FOR  0x00000001
#define FF_DEBUG_VIS_MV_B_FOR  0x00000002
#define FF_DEBUG_VIS_MV_B_BACK 0x00000004
#define QTAV_NO_VISMV 1
#endif

#ifndef AV_PIX_FMT_FLAG_PSEUDOPAL
#define AV_PIX_FMT_FLAG_PSEUDOPAL 0
#endif

#ifndef AV_INPUT_BUFFER_MIN_SIZE
#define AV_INPUT_BUFFER_MIN_SIZE 16384
#endif

#if LIBAVCODEC_VERSION_INT < AV_VERSION_INT(56,56,100)
#define AV_INPUT_BUFFER_PADDING_SIZE FF_INPUT_BUFFER_PADDING_SIZE
#endif
