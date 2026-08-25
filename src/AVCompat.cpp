/******************************************************************************
    QtAV:  Multimedia framework based on Qt and FFmpeg
    Copyright (C) 2012-2016 Wang Bin <wbsecg1@gmail.com>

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

#include "QtAV/private/AVCompat.h"
#include "QtAV/version.h"

#if !FFMPEG_MODULE_CHECK(LIBAVFORMAT, 56, 4, 101)
int avio_feof(AVIOContext *s)
{
#if QTAV_USE_FFMPEG(LIBAVFORMAT)
    return url_feof(s);
#else
    return s && s->eof_reached;
#endif
}
#endif
#if QTAV_USE_LIBAV(LIBAVFORMAT)
int avformat_alloc_output_context2(AVFormatContext **avctx, AVOutputFormat *oformat, const char *format, const char *filename)
{
    AVFormatContext *s = avformat_alloc_context();
    int ret = 0;

    *avctx = NULL;
    if (!s)
        goto nomem;

    if (!oformat) {
        if (format) {
            oformat = av_guess_format(format, NULL, NULL);
            if (!oformat) {
                av_log(s, AV_LOG_ERROR, "Requested output format '%s' is not a suitable output format\n", format);
                ret = AVERROR(EINVAL);
                goto error;
            }
        } else {
            oformat = av_guess_format(NULL, filename, NULL);
            if (!oformat) {
                ret = AVERROR(EINVAL);
                av_log(s, AV_LOG_ERROR, "Unable to find a suitable output format for '%s'\n",
                       filename);
                goto error;
            }
        }
    }

    s->oformat = oformat;
    if (s->oformat->priv_data_size > 0) {
        s->priv_data = av_mallocz(s->oformat->priv_data_size);
        if (!s->priv_data)
            goto nomem;
        if (s->oformat->priv_class) {
            *(const AVClass**)s->priv_data= s->oformat->priv_class;
            av_opt_set_defaults(s->priv_data);
        }
    } else
        s->priv_data = NULL;

    if (filename)
        av_strlcpy(s->filename, filename, sizeof(s->filename));
    *avctx = s;
    return 0;
nomem:
    av_log(s, AV_LOG_ERROR, "Out of memory\n");
    ret = AVERROR(ENOMEM);
error:
    avformat_free_context(s);
    return ret;
}
#endif //QTAV_USE_LIBAV(LIBAVFORMAT)
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 32, 0)
static const struct {
    const char *name;
    int         nb_channels;
    uint64_t     layout;
} channel_layout_map[] = {
    { "mono",        1,  AV_CH_LAYOUT_MONO },
    { "stereo",      2,  AV_CH_LAYOUT_STEREO },
    { "4.0",         4,  AV_CH_LAYOUT_4POINT0 },
    { "quad",        4,  AV_CH_LAYOUT_QUAD },
    { "5.0",         5,  AV_CH_LAYOUT_5POINT0 },
    { "5.0",         5,  AV_CH_LAYOUT_5POINT0_BACK },
    { "5.1",         6,  AV_CH_LAYOUT_5POINT1 },
    { "5.1",         6,  AV_CH_LAYOUT_5POINT1_BACK },
    { "5.1+downmix", 8,  AV_CH_LAYOUT_5POINT1|AV_CH_LAYOUT_STEREO_DOWNMIX, },
    { "7.1",         8,  AV_CH_LAYOUT_7POINT1 },
    { "7.1(wide)",   8,  AV_CH_LAYOUT_7POINT1_WIDE },
    { "7.1+downmix", 10, AV_CH_LAYOUT_7POINT1|AV_CH_LAYOUT_STEREO_DOWNMIX, },
    { 0 }
};
int64_t av_get_default_channel_layout(int nb_channels) {
    int i;
    for (i = 0; i < FF_ARRAY_ELEMS(channel_layout_map); i++)
        if (nb_channels == channel_layout_map[i].nb_channels)
            return channel_layout_map[i].layout;
    return 0;
}
#endif

/*
 * always need this function if avresample available
 * use AVAudioResampleContext to avoid func type confliction when swr is also available
 */
#if QTAV_HAVE(AVRESAMPLE)
AVAudioResampleContext *swr_alloc_set_opts(AVAudioResampleContext *s
                                      , int64_t out_ch_layout
                                      , enum AVSampleFormat out_sample_fmt
                                      , int out_sample_rate
                                      , int64_t in_ch_layout
                                      , enum AVSampleFormat in_sample_fmt
                                      , int in_sample_rate
                                      , int log_offset, void *log_ctx)
{
    //DO NOT use swr_alloc() because it's not defined as a macro in QtAV_Compat.h
    if (!s)
        s = avresample_alloc_context();
    if (!s)
        return 0;

    Q_UNUSED(log_offset);
    Q_UNUSED(log_ctx);

    av_opt_set_int(s, "out_channel_layout", out_ch_layout  , 0);
    av_opt_set_int(s, "out_sample_fmt"    , out_sample_fmt , 0);
    av_opt_set_int(s, "out_sample_rate"   , out_sample_rate, 0);
    av_opt_set_int(s, "in_channel_layout" , in_ch_layout   , 0);
    av_opt_set_int(s, "in_sample_fmt"     , in_sample_fmt  , 0);
    av_opt_set_int(s, "in_sample_rate"    , in_sample_rate , 0);
    return s;
}
#endif

#if !AV_MODULE_CHECK(LIBAVUTIL, 52, 3, 0, 13, 100)
extern const AVPixFmtDescriptor av_pix_fmt_descriptors[];
const AVPixFmtDescriptor *av_pix_fmt_desc_get(AVPixelFormat pix_fmt)
{
    if (pix_fmt < 0 || pix_fmt >= QTAV_PIX_FMT_C(NB))
        return NULL;
    return &av_pix_fmt_descriptors[pix_fmt];
}

const AVPixFmtDescriptor *av_pix_fmt_desc_next(const AVPixFmtDescriptor *prev)
{
    if (!prev)
        return &av_pix_fmt_descriptors[0];
    // can not use sizeof(av_pix_fmt_descriptors)
    while (prev - av_pix_fmt_descriptors < QTAV_PIX_FMT_C(NB) - 1) {
        prev++;
        if (prev->name)
            return prev;
    }
    return NULL;
}

AVPixelFormat av_pix_fmt_desc_get_id(const AVPixFmtDescriptor *desc)
{
    if (desc < av_pix_fmt_descriptors ||
        desc >= av_pix_fmt_descriptors + QTAV_PIX_FMT_C(NB))
        return QTAV_PIX_FMT_C(NONE);

    return AVPixelFormat(desc - av_pix_fmt_descriptors);
}
#endif // !AV_MODULE_CHECK(LIBAVUTIL, 52, 3, 0, 13, 100)
#if !FFMPEG_MODULE_CHECK(LIBAVUTIL, 52, 48, 101)
enum AVColorSpace av_frame_get_colorspace(const AVFrame *frame)
{
    if (!frame)
        return AVCOL_SPC_NB;
#if LIBAV_MODULE_CHECK(LIBAVUTIL, 53, 16, 0) //8c02adc
    return frame->colorspace;
#endif
    return AVCOL_SPC_NB;
}

enum AVColorRange av_frame_get_color_range(const AVFrame *frame)
{
    if (!frame)
        return AVCOL_RANGE_UNSPECIFIED;
#if LIBAV_MODULE_CHECK(LIBAVUTIL, 53, 16, 0) //8c02adc
    return frame->color_range;
#endif
    return AVCOL_RANGE_UNSPECIFIED;
}
#endif //!FFMPEG_MODULE_CHECK(LIBAVUTIL, 52, 28, 101)
#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(52, 38, 100)
int av_pix_fmt_count_planes(AVPixelFormat pix_fmt)
{
    const AVPixFmtDescriptor *desc = av_pix_fmt_desc_get(pix_fmt);
    int i, planes[4] = { 0 }, ret = 0;

    if (!desc)
        return AVERROR(EINVAL);

    for (i = 0; i < desc->nb_components; i++)
        planes[desc->comp[i].plane] = 1;
    for (i = 0; i < (int)FF_ARRAY_ELEMS(planes); i++)
        ret += planes[i];
    return ret;
}
#endif //AV_VERSION_INT(52, 38, 100)

#if LIBAVUTIL_VERSION_INT < AV_VERSION_INT(51, 73, 101)
int av_samples_copy(uint8_t **dst, uint8_t * const *src, int dst_offset,
                    int src_offset, int nb_samples, int nb_channels,
                    enum AVSampleFormat sample_fmt)
{
    int planar      = av_sample_fmt_is_planar(sample_fmt);
    int planes      = planar ? nb_channels : 1;
    int block_align = av_get_bytes_per_sample(sample_fmt) * (planar ? 1 : nb_channels);
    int data_size   = nb_samples * block_align;
    int i;

    dst_offset *= block_align;
    src_offset *= block_align;

    if((dst[0] < src[0] ? src[0] - dst[0] : dst[0] - src[0]) >= data_size) {
        for (i = 0; i < planes; i++)
            memcpy(dst[i] + dst_offset, src[i] + src_offset, data_size);
    } else {
        for (i = 0; i < planes; i++)
            memmove(dst[i] + dst_offset, src[i] + src_offset, data_size);
    }

    return 0;
}
#endif //AV_VERSION_INT(51, 73, 101)

#if QTAV_USE_LIBAV(LIBAVCODEC)
const char *avcodec_get_name(enum AVCodecID id)
{
    const AVCodecDescriptor *cd;
    AVCodec *codec;

    if (id == AV_CODEC_ID_NONE)
        return "none";
    cd = avcodec_descriptor_get(id);
    if (cd)
        return cd->name;
    av_log(NULL, AV_LOG_WARNING, "Codec 0x%x is not in the full list.\n", id);
    codec = avcodec_find_decoder(id);
    if (codec)
        return codec->name;
    codec = avcodec_find_encoder(id);
    if (codec)
        return codec->name;
    return "unknown_codec";
}
#endif

#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 55, 0, 68, 100)
void av_packet_rescale_ts(AVPacket *pkt, AVRational src_tb, AVRational dst_tb)
{
    if (pkt->pts != (int64_t)AV_NOPTS_VALUE)
        pkt->pts = av_rescale_q(pkt->pts, src_tb, dst_tb);
    if (pkt->dts != (int64_t)AV_NOPTS_VALUE)
        pkt->dts = av_rescale_q(pkt->dts, src_tb, dst_tb);
    if (pkt->duration > 0)
        pkt->duration = av_rescale_q(pkt->duration, src_tb, dst_tb);
    if (pkt->convergence_duration > 0)
        pkt->convergence_duration = av_rescale_q(pkt->convergence_duration, src_tb, dst_tb);
}
#endif
// since libav-11, ffmpeg-2.1
#if !LIBAV_MODULE_CHECK(LIBAVCODEC, 56, 1, 0) && !FFMPEG_MODULE_CHECK(LIBAVCODEC, 55, 39, 100)
int av_packet_copy_props(AVPacket *dst, const AVPacket *src)
{
    dst->pts                  = src->pts;
    dst->dts                  = src->dts;
    dst->pos                  = src->pos;
    dst->duration             = src->duration;
    dst->convergence_duration = src->convergence_duration;
    dst->flags                = src->flags;
    dst->stream_index         = src->stream_index;

    for (int i = 0; i < src->side_data_elems; i++) {
         enum AVPacketSideDataType type = src->side_data[i].type;
         int size          = src->side_data[i].size;
         uint8_t *src_data = src->side_data[i].data;
         uint8_t *dst_data = av_packet_new_side_data(dst, type, size);

        if (!dst_data) {
            av_packet_free_side_data(dst);
            return AVERROR(ENOMEM);
        }
        memcpy(dst_data, src_data, size);
    }

    return 0;
}

#endif
// since libav-10, ffmpeg-2.1
#if !LIBAV_MODULE_CHECK(LIBAVCODEC, 55, 34, 1) && !FFMPEG_MODULE_CHECK(LIBAVCODEC, 55, 39, 100)
void av_packet_free_side_data(AVPacket *pkt)
{
    for (int i = 0; i < pkt->side_data_elems; ++i)
        av_freep(&pkt->side_data[i].data);
    av_freep(&pkt->side_data);
    pkt->side_data_elems = 0;
}
#endif
#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 34, 1, 39, 101)
int av_packet_ref(AVPacket *dst, const AVPacket *src)
{
#if QTAV_USE_FFMPEG(LIBAVCODEC)
    return av_copy_packet(dst, const_cast<AVPacket*>(src)); // not const in these versions
#else // libav <=11 has no av_copy_packet
#define DUP_DATA(dst, src, size, padding)                               \
    do {                                                                \
        void *data;                                                     \
        if (padding) {                                                  \
            if ((unsigned)(size) >                                      \
                (unsigned)(size) + FF_INPUT_BUFFER_PADDING_SIZE)        \
                goto failed_alloc;                                      \
            data = av_malloc(size + FF_INPUT_BUFFER_PADDING_SIZE);      \
        } else {                                                        \
            data = av_malloc(size);                                     \
        }                                                               \
        if (!data)                                                      \
            goto failed_alloc;                                          \
        memcpy(data, src, size);                                        \
        if (padding)                                                    \
            memset((uint8_t*)data + size, 0,                           \
                   FF_INPUT_BUFFER_PADDING_SIZE);                       \
        *((void**)&dst) = data;                                                     \
    } while (0)

    *dst = *src;
    dst->data      = NULL;
    dst->side_data = NULL;
    DUP_DATA(dst->data, src->data, dst->size, 1);
    dst->destruct = av_destruct_packet;
    if (dst->side_data_elems) {
        int i;
        DUP_DATA(dst->side_data, src->side_data,
                dst->side_data_elems * sizeof(*dst->side_data), 0);
        memset(dst->side_data, 0,
                dst->side_data_elems * sizeof(*dst->side_data));
        for (i = 0; i < dst->side_data_elems; i++) {
            DUP_DATA(dst->side_data[i].data, src->side_data[i].data, src->side_data[i].size, 1);
            dst->side_data[i].size = src->side_data[i].size;
            dst->side_data[i].type = src->side_data[i].type;
        }
    }
    return 0;
failed_alloc:
    av_destruct_packet(dst);
    return AVERROR(ENOMEM);
#endif
}
#endif
#if !AV_MODULE_CHECK(LIBAVCODEC, 55, 52, 0, 63, 100)
void avcodec_free_context(AVCodecContext **pavctx)
{

    AVCodecContext *avctx = *pavctx;
    if (!avctx)
        return;
    avcodec_close(avctx);
    av_freep(&avctx->extradata);
    av_freep(&avctx->subtitle_header);
    av_freep(&avctx->intra_matrix);
    av_freep(&avctx->inter_matrix);
    av_freep(&avctx->rc_override);
    av_freep(pavctx);
}
#endif

const char *get_codec_long_name(enum AVCodecID id)
{
    if (id == AV_CODEC_ID_NONE)
        return "none";
    const AVCodecDescriptor *cd = avcodec_descriptor_get(id);
    if (cd)
        return cd->long_name;
    av_log(NULL, AV_LOG_WARNING, "Codec 0x%x is not in the full list.\n", id);
    const AVCodec *codec = avcodec_find_decoder(id);
    if (codec)
        return codec->long_name;
    codec = avcodec_find_encoder(id);
    if (codec)
        return codec->long_name;
    return "unknown_codec";
}

#if QTAV_HAVE(AVFILTER)
#if !AV_MODULE_CHECK(LIBAVFILTER, 2, 22, 0, 79, 100) //FF_API_AVFILTERPAD_PUBLIC
const char *avfilter_pad_get_name(const AVFilterPad *pads, int pad_idx)
{
    return pads[pad_idx].name;
}

enum AVMediaType avfilter_pad_get_type(const AVFilterPad *pads, int pad_idx)
{
    return pads[pad_idx].type;
}
#endif
#endif //QTAV_HAVE(AVFILTER)

/* ---------------------------------------------------------------------------
 * FFmpeg 5.0 ~ 9.0 에서 없어진 것들. 선언은 AVCompat.h 에 있다.
 */

#if LIBAVCODEC_VERSION_MAJOR >= 59
/*
 * 열거 API 흉내.
 *
 * 새 API 는 불투명한 반복자를 부르는 쪽이 들고 있어야 하는데, 옛 API 는
 * "앞에 받은 것" 만 넘겨준다. 그래서 반복자를 여기 정적으로 둔다.
 *
 * **한 번에 한 순회만 돈다는 전제다.** 0 을 주면 처음부터 다시 시작하므로
 * 순회를 겹쳐 돌리면 어긋난다. QtAV 는 코덱·포맷 목록을 만들 때만 쓴다.
 */
const AVCodec *av_codec_next(const AVCodec *c)
{
    static void *it = NULL;

    if (!c)
        it = NULL;

    return av_codec_iterate(&it);
}

const AVInputFormat *av_iformat_next(const AVInputFormat *f)
{
    static void *it = NULL;

    if (!f)
        it = NULL;

    return av_demuxer_iterate(&it);
}
#endif

#if defined(LIBAVFILTER_VERSION_MAJOR) && LIBAVFILTER_VERSION_MAJOR >= 8
const AVFilter *avfilter_next(const AVFilter *f)
{
    static void *it = NULL;

    if (!f)
        it = NULL;

    return av_filter_iterate(&it);
}
#endif

#if LIBAVUTIL_VERSION_MAJOR >= 59
/*
 * 채널 레이아웃 마스크 <-> 구조체.
 *
 * 마스크로 표현이 안 되는 배치(앰비소닉, 사용자 지정)는 0 이 된다.
 * 그건 옛 API 도 마찬가지였으므로 부르는 쪽 동작이 안 바뀐다.
 */
int64_t av_get_default_channel_layout(int nb_channels)
{
    AVChannelLayout ch;
    int64_t mask = 0;

    av_channel_layout_default(&ch, nb_channels);

    if (ch.order == AV_CHANNEL_ORDER_NATIVE)
        mask = (int64_t)ch.u.mask;

    av_channel_layout_uninit(&ch);

    return mask;
}

int av_get_channel_layout_nb_channels(uint64_t channel_layout)
{
    AVChannelLayout ch;
    int n = 0;

    if (av_channel_layout_from_mask(&ch, channel_layout) < 0)
        return 0;

    n = ch.nb_channels;
    av_channel_layout_uninit(&ch);

    return n;
}

void av_get_channel_layout_string(char *buf, int buf_size, int nb_channels, uint64_t channel_layout)
{
    AVChannelLayout ch;

    if (!buf || buf_size <= 0)
        return;

    buf[0] = 0;

    /*
     * 마스크가 0 이면 개수로 기본 배치를 만든다. 옛 함수가 그렇게 했다 -
     * 여기서 안 하면 이름이 빈 문자열로 나온다.
     */
    if (channel_layout) {
        if (av_channel_layout_from_mask(&ch, channel_layout) < 0)
            return;
    } else {
        if (nb_channels <= 0)
            return;
        av_channel_layout_default(&ch, nb_channels);
    }

    av_channel_layout_describe(&ch, buf, (size_t)buf_size);
    av_channel_layout_uninit(&ch);
}
#endif

#if defined(LIBSWRESAMPLE_VERSION_MAJOR) && LIBSWRESAMPLE_VERSION_MAJOR >= 5
struct SwrContext *swr_alloc_set_opts(struct SwrContext *s,
                                      int64_t out_ch_layout, enum AVSampleFormat out_sample_fmt, int out_sample_rate,
                                      int64_t  in_ch_layout, enum AVSampleFormat  in_sample_fmt, int  in_sample_rate,
                                      int log_offset, void *log_ctx)
{
    AVChannelLayout out_ch;
    AVChannelLayout in_ch;
    int ret;

    if (av_channel_layout_from_mask(&out_ch, (uint64_t)out_ch_layout) < 0)
        return NULL;

    if (av_channel_layout_from_mask(&in_ch, (uint64_t)in_ch_layout) < 0) {
        av_channel_layout_uninit(&out_ch);
        return NULL;
    }

    /*
     * 새 함수는 SwrContext** 를 받아 **있으면 그 자리에서 다시 설정한다.**
     * 옛 함수와 같은 뜻이므로 그대로 넘긴다.
     */
    ret = swr_alloc_set_opts2(&s,
                              &out_ch, out_sample_fmt, out_sample_rate,
                              &in_ch,  in_sample_fmt,  in_sample_rate,
                              log_offset, log_ctx);

    av_channel_layout_uninit(&out_ch);
    av_channel_layout_uninit(&in_ch);

    if (ret < 0)
        return NULL;

    return s;
}
#endif

/*
 * 코덱이 지원하는 값 목록. 선언과 까닭은 AVCompat.h 참고.
 */
#if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(61, 13, 100)
static const void *qtav_codec_config(const AVCodec *codec, enum AVCodecConfig cfg)
{
    const void *list = NULL;

    if (!codec)
        return NULL;

    /*
     * 실패하면 NULL 이다. 성공해도 "제한 없음" 이면 NULL 을 준다 -
     * 옛 배열이 NULL 이던 것과 뜻이 같아서 부르는 쪽이 안 바뀐다.
     */
    if (avcodec_get_supported_config(NULL, codec, cfg, 0, &list, NULL) < 0)
        return NULL;

    return list;
}

const enum AVSampleFormat *qtav_codec_sample_fmts(const AVCodec *codec)
{
    return (const enum AVSampleFormat *)qtav_codec_config(codec, AV_CODEC_CONFIG_SAMPLE_FORMAT);
}

const int *qtav_codec_samplerates(const AVCodec *codec)
{
    return (const int *)qtav_codec_config(codec, AV_CODEC_CONFIG_SAMPLE_RATE);
}

const enum AVPixelFormat *qtav_codec_pix_fmts(const AVCodec *codec)
{
    return (const enum AVPixelFormat *)qtav_codec_config(codec, AV_CODEC_CONFIG_PIX_FORMAT);
}

int64_t qtav_codec_first_ch_layout(const AVCodec *codec)
{
    const AVChannelLayout *l =
            (const AVChannelLayout *)qtav_codec_config(codec, AV_CODEC_CONFIG_CHANNEL_LAYOUT);

    if (!l || l->nb_channels <= 0)
        return 0;

    // 마스크로 표현이 안 되는 배치는 0 이다. 옛 배열도 마스크뿐이었다
    if (l->order != AV_CHANNEL_ORDER_NATIVE)
        return 0;

    return (int64_t)l->u.mask;
}

#else /* 옛 FFmpeg - 배열을 그대로 준다 */

const enum AVSampleFormat *qtav_codec_sample_fmts(const AVCodec *codec)
{
    return codec ? codec->sample_fmts : NULL;
}

const int *qtav_codec_samplerates(const AVCodec *codec)
{
    return codec ? codec->supported_samplerates : NULL;
}

const enum AVPixelFormat *qtav_codec_pix_fmts(const AVCodec *codec)
{
    return codec ? codec->pix_fmts : NULL;
}

int64_t qtav_codec_first_ch_layout(const AVCodec *codec)
{
    if (!codec || !codec->channel_layouts)
        return 0;

    return (int64_t)codec->channel_layouts[0];
}
#endif

int qtav_decode_frame(AVCodecContext *avctx, AVFrame *frame, int *got_frame, const AVPacket *pkt)
{
    int ret;

    if (got_frame)
        *got_frame = 0;

#if LIBAVCODEC_VERSION_MAJOR >= 59
    if (pkt && pkt->size > 0) {
        ret = avcodec_send_packet(avctx, pkt);

        /*
         * EAGAIN 은 "받아 가기 전에는 더 못 넣는다" 는 뜻이지 오류가 아니다.
         * 옛 API 에는 그런 상태가 없었으므로, 넣기를 건너뛰고 받기부터 한다.
         * 그러면 다음 호출에서 같은 패킷이 다시 들어온다.
         */
        if (ret < 0 && ret != AVERROR(EAGAIN) && ret != AVERROR_EOF)
            return ret;
    } else {
        // 비우기. 두 번 불러도 EOF 만 돌아오므로 그냥 넘긴다
        avcodec_send_packet(avctx, NULL);
    }

    ret = avcodec_receive_frame(avctx, frame);

    if (ret < 0) {
        // 아직 못 낸다 / 다 냈다. 둘 다 오류가 아니다
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            return pkt ? pkt->size : 0;
        return ret;
    }

    if (got_frame)
        *got_frame = 1;

    return pkt ? pkt->size : 0;
#else
    AVPacket eofpkt;

    if (!pkt) {
        av_init_packet(&eofpkt);
        eofpkt.data = NULL;
        eofpkt.size = 0;
        pkt = &eofpkt;
    }

    if (avctx->codec_type == AVMEDIA_TYPE_AUDIO)
        ret = avcodec_decode_audio4(avctx, frame, got_frame, (AVPacket*)pkt);
    else
        ret = avcodec_decode_video2(avctx, frame, got_frame, (AVPacket*)pkt);

    return ret;
#endif
}

/*
 * 인코딩 한 번. 디코딩 쪽과 같은 까닭으로 옛 모양을 유지한다.
 *
 * frame 이 NULL 이면 비우기다.
 */
int qtav_encode_frame(AVCodecContext *avctx, AVPacket *pkt, const AVFrame *frame, int *got_packet)
{
    int ret;

    if (got_packet)
        *got_packet = 0;

#if LIBAVCODEC_VERSION_MAJOR >= 59
    ret = avcodec_send_frame(avctx, frame);

    // 아직 못 받는다는 뜻이지 오류가 아니다. 받기부터 해 본다
    if (ret < 0 && ret != AVERROR(EAGAIN) && ret != AVERROR_EOF)
        return ret;

    ret = avcodec_receive_packet(avctx, pkt);

    if (ret < 0) {
        if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF)
            return 0;
        return ret;
    }

    if (got_packet)
        *got_packet = 1;

    return 0;
#else
    if (avctx->codec_type == AVMEDIA_TYPE_AUDIO)
        return avcodec_encode_audio2(avctx, pkt, frame, got_packet);

    return avcodec_encode_video2(avctx, pkt, frame, got_packet);
#endif
}

void qtav_packet_init(AVPacket *pkt)
{
    if (!pkt)
        return;

    memset(pkt, 0, sizeof(*pkt));

    // av_init_packet 이 0 이 아닌 값으로 두던 것들
    pkt->pts = AV_NOPTS_VALUE;
    pkt->dts = AV_NOPTS_VALUE;
    pkt->pos = -1;

#if LIBAVCODEC_VERSION_MAJOR >= 59
    /*
     * **분모를 1 로 둔다. memset 만 하면 {0, 0} 이 된다.**
     *
     * FFmpeg 의 get_packet_defaults 도 av_make_q(0, 1) 을 넣는다. 0/0 인 유리수를
     * 그대로 두면 이 값으로 시간을 환산하는 자리에서 0 으로 나눈다.
     */
    pkt->time_base.num = 0;
    pkt->time_base.den = 1;
#endif
}

int qtav_copy_context(AVCodecContext *dst, const AVCodecContext *src)
{
    if (!dst || !src)
        return AVERROR(EINVAL);

#if LIBAVCODEC_VERSION_MAJOR >= 59
    AVCodecParameters *par = avcodec_parameters_alloc();
    int ret;

    if (!par)
        return AVERROR(ENOMEM);

    ret = avcodec_parameters_from_context(par, src);
    if (ret >= 0)
        ret = avcodec_parameters_to_context(dst, par);

    avcodec_parameters_free(&par);

    if (ret < 0)
        return ret;

    // 파라미터가 안 담는 것. 시간 기준이 없으면 pts 가 어긋난다
    dst->time_base = src->time_base;
    dst->framerate = src->framerate;
    dst->pkt_timebase = src->pkt_timebase;

    return 0;
#else
    return avcodec_copy_context(dst, (AVCodecContext*)src);
#endif
}

uint8_t *qtav_stream_side_data(const AVStream *st, enum AVPacketSideDataType type, size_t *size)
{
    if (size)
        *size = 0;
    if (!st)
        return NULL;

#if LIBAVFORMAT_VERSION_MAJOR >= 61
    {
        const AVPacketSideData *sd = av_packet_side_data_get(st->codecpar->coded_side_data,
                                                            st->codecpar->nb_coded_side_data,
                                                            type);
        if (!sd)
            return NULL;

        if (size)
            *size = sd->size;

        return sd->data;
    }
#else
    {
        int n = 0;
        uint8_t *p = av_stream_get_side_data((AVStream*)st, type, &n);
        if (p && size)
            *size = (size_t)n;
        return p;
    }
#endif
}
