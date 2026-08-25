# [QtAV](http://www.qtav.org)  [![Build Status](https://travis-ci.org/wang-bin/QtAV.svg)](https://travis-ci.org/wang-bin/QtAV) [![Appveyor](https://ci.appveyor.com/api/projects/status/github/wang-bin/qtav?svg=true&passingText=windows%20-%20OK)](https://ci.appveyor.com/project/wang-bin/qtav)

QtAV is a multimedia playback library based on Qt and FFmpeg. It can help you to write a player
with less effort than ever before.

QtAV has been added to FFmpeg projects page [http://ffmpeg.org/projects.html](http://ffmpeg.org/projects.html)

**QtAV is free software licensed under the term of LGPL v2.1. The player example is licensed under GPL v3.  If you use QtAV or its constituent libraries,
you must adhere to the terms of the license in question.**


#### [Home page](http://www.qtav.org)

### Features

QtAV can meet your most demands

- Hardware decoding suppprt: DXVA2, VAAPI, VDA/VideoToolbox, CedarX, CUDA(the 1st player support CUDA on linux?)
- OpenGL and ES2 support for almost all formats including Hi10P videos (The 1st player/library support 10bit in ES2? VLC, XBMC, mplayer does not support now)
- Real time preview
- Video capture in rgb and yuv format
- OSD and custom filters
- Filters in libavfilter, for example stero3d, blur
- Subtitle track select. Dynamic change FFmpeg and libass engine
- Play frame by frame
- Playback speed control
- Variant streams: locale file, http, rtsp etc. and your custom streams
- Audio channel, tracks and external audio tracks
- Dynamically change render engine when playing.
- Dynamically change video decoder
- Multiple video outputs for 1 player
- Video eq(software and OpenGL): brightness, contrast, saturation, hue
- QML support. Most playback APIs are compatible with QtMultimedia module
- Compatibility: QtAV can be built with Qt4 and Qt5 and Qt6, FFmpeg(>=1.0, **including 5.x - 9.x**) and [Libav](http://libav.org) (>=9.0). See *FFmpeg 5.x - 9.x support* below.



### FFmpeg 5.x - 9.x support

Upstream QtAV targets FFmpeg 4.x. This fork was ported to build and run against
modern FFmpeg (verified with **9.0**, libavcodec 63 / libavutil 61) while still
building against the old versions.

Removed functions whose meaning is unchanged are shimmed in
`src/QtAV/private/AVCompat.h`. Everything whose **behaviour** changed - struct
fields, packet ownership, context lifetime - was fixed at the call site instead:
a macro that hides a behaviour change compiles fine and then quietly does the
wrong thing at runtime.

What changed, in short:

- registration / iteration (`av_register_all`, `av_codec_next`, ...) - shimmed
- channel layout: `channels` + `channel_layout` became one `AVChannelLayout`.
  Read and written through the `QTAV_CH_LAYOUT` / `QTAV_SET_CH_LAYOUT` macros.
  A stream whose container does not record a layout (`pcm_mulaw` in AVI, for
  one) now arrives as `AV_CHANNEL_ORDER_UNSPEC`: `avformat_find_stream_info()`
  used to guess one, and no longer does - the `ffmpeg` tool does its own
  guessing and prints *Guessed Channel Layout*. `QTAV_CH_LAYOUT` therefore
  derives a default layout from the channel count, and `AVDecoder` fills the
  context in before opening it so decoded frames inherit it. Returning 0 here
  makes `AudioFormat` invalid, which silently drops every decoded audio frame -
  the video plays and there is simply no sound
- codec capability arrays (`AVCodec::pix_fmts` and friends) - now queried with
  `avcodec_get_supported_config()`. **They can be NULL meaning "no restriction"**,
  so every first-element read is guarded now
- decoding / encoding moved to send-receive. The encoder no longer writes into a
  caller supplied buffer: lavc allocates the packet and the caller must unref it
- `AVStream::codec` is gone. The demuxer now **owns** a context built from
  `codecpar` for each stream; the muxer copies the encoder context into
  `stream->codecpar`
- `FF_PROFILE_*` renamed to `AV_PROFILE_*`
- gone for good: pseudo palette, motion vector visualisation (`vismv`),
  `AVInputFormat::read_seek`, `AVPicture`, libavresample

#### Building

    cmake -S . -B build
    cmake --build build -j

**Delete the CMake cache when switching FFmpeg versions.** `FFMPEG_DIR` and the
include paths are cached, so an existing `build/CMakeCache.txt` keeps pointing at
the old FFmpeg no matter what is installed.

Only `${FFMPEG_DIR}/include` is added to the include path, never the per-library
directories: `libavutil` contains `time.h`, `error.h`, `common.h`, `log.h`,
`mem.h` and `file.h`, which shadow the system headers and break `<ctime>` for
every file that includes a Qt header.

CMake 4 is required to see `cmake_minimum_required(VERSION 3.16)`; the original
2.8.11 fails to configure at all.

Compiler warnings have been cleaned up (GCC 16 / Qt 6) and **`-fpermissive`
is not used**.
It was needed only for the return types FFmpeg 5.0 made const
(`avcodec_find_*`, `av_find_input_format`, `av_guess_format`); those variables
are const now. Please fix the declaration rather than turning the flag back on -
with it enabled a new const violation is only a warning among many.

Two smaller things the flag used to hide:

- the `avio_alloc_context()` write callback takes a `const uint8_t*`. FFmpeg
  added that in 7.1 but kept it behind `FF_API_AVIO_WRITE_NONCONST` until
  libavformat 62, so the guard here is `LIBAVFORMAT_VERSION_MAJOR >= 62`, not
  the 7.1 version
- `QByteArray::constData()` cast to a writable pointer does not detach. Where
  the array is shared - or is a `fromRawData` view onto a decoded frame, as in
  `AudioOutput::receiveData()` - writing through it corrupts somebody else's
  buffer. Use `data()`

### Extensible Framework

  Some components in QtAV are designed to be extensible. For example, you can write your decoder, audio output for particular platform. [Here is a very good example to add cedar hardware accelerated decoder for A13-OLinuXino](https://github.com/mireq/QtAV/commit/d7b428c1dae66b2a85b7a6bfa7b253980b5b963c)


# For Developers

#### Requirements
    
    pacman -S mingw-w64-x86_64-qt6
    pacman -S mingw-w64-x86_64-ffmpeg      # 5.x - 9.x. the pinned ffmpeg4.4 package is no longer needed
    
#### Build

This fork builds with CMake - see *[Building](#building)* above, and read the
note about deleting the CMake cache when the FFmpeg version changes.

The upstream wiki still applies to everything else:
[Build QtAV](https://github.com/wang-bin/QtAV/wiki/Build-QtAV) and
[QtAV Build Configurations](https://github.com/wang-bin/QtAV/wiki/QtAV-Build-Configurations)

#### How To Write a Player

Write a media player using QtAV is quite easy.

    GLWidgetRenderer2 renderer;
    renderer.show();
    AVPlayer player;
    player.setRenderer(&renderer);
    player.play("test.avi");

For more detail to using QtAV, see the wiki [Use QtAV In Your Project](https://github.com/wang-bin/QtAV/wiki/Use-QtAV-In-Your-Projects) or examples.


QtAV can also be used in **Qml**

    import QtQuick 2.0
    import QtAV 1.6
    Item {
        Video {
            id: video
            source: "test.mp4"
        }
        MouseArea {
            anchors.fill: parent
            onClicked: video.play()
        }
    }

### How To Contribute

- [Fork](https://github.com/wang-bin/QtAV/fork) QtAV project on github and make a branch. Commit in that branch, and push, then create a pull request to be reviewed and merged.
- [Create an issue](https://github.com/wang-bin/QtAV/issues/new) if you have any problem when using QtAV or you find a bug, etc.
- What you can do: translation, write document, wiki, find or fix bugs, give your idea for this project etc.

#### Contributors

- Wang Bin(Lucas Wang): creator, maintainer
- Gianluigi Tiesi(sherpya): avdevice input support
- Stefan Ladage: QIODevice support. Wiki about build QtAV for iOS. Let OpenAL work on OSX and iOS
- Miroslav Bendik: Cedarv support. Better qmlvideofx appearance
- theoribeiro: initial QML support
- Vito Covito: interrupt callback
- Alexander, Marius Wachtler, Petar Koretić, Sandro Cavazzoni(skaman), Dimitri E. Prado, karlox ...

For End Users
-------------

#### Player Commandline Options

Run `player -h`


#### Default Shortcuts

- Double click: fullscreen switch
- Ctrl+O: open a file
- Space: pause/continue
- F: fullscreen on/off
- T: stays on top on/off
- N/B: show the next/previous frame. Continue the playing by pressing "Space"
- O: OSD
- P: replay
- Q/ESC: quit
- S: stop
- A: switch aspect ratio
- R: rotate 90
- M: mute on/off
- Up / Down: volume + / -
- Ctrl+Up/Down: speed + / -
- -> / <-: seek forward / backward
- Crtl+Wheel: zoom in/out
- Drag and drop a media file to player


Screenshots
----------

Use QtAV in QML with OpenGL shaders(example is from qtmultimedia. But qtmultimedia is replaced by QtAV)

![Alt text](https://sourceforge.net/p/qtav/screenshot/QtAV-QML-Shader.jpg "QtAV QML Shaders")

![Alt text](http://www.qtav.org/screenshots/player-OSX.jpg "player on OSX")

![QMLPlayer](http://www.qtav.org/screenshots/QMLPlayer-preview-ubuntu.jpg "QMLPlayer")

![Alt text](http://www.qtav.org/screenshots/videowall.png "video wall")



***
### [Donate 捐赠](http://www.qtav.org/donate.html)




> Copyright &copy; Wang Bin wbsecg1@gmail.com

> 2013-01-21
