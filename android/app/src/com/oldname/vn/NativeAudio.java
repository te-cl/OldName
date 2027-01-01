package com.oldname.vn;

import android.content.Context;
import android.content.res.AssetFileDescriptor;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.media.MediaPlayer;

import java.io.File;

/** 原生引擎的音频后端：MediaPlayer 播放配乐资产，AudioTrack 播放程序合成的音效。 */
public final class NativeAudio {
    private static Context appCtx;
    private static MediaPlayer bgm;
    private static AudioTrack sfxTrack;
    private static int sfxRate = 0;
    private static boolean paused = false;
    private static boolean bgmMissing = false;

    private NativeAudio() {}

    public static synchronized void attach(Context ctx) {
        if (ctx != null && appCtx == null) appCtx = ctx.getApplicationContext();
    }

    public static synchronized void playBgm(String path, int vol) {
        stopBgm();
        bgmMissing = false;
        float v = Math.max(0f, Math.min(1f, vol / 100f));
        try {
            MediaPlayer mp = new MediaPlayer();
            mp.setAudioStreamType(AudioManager.STREAM_MUSIC);
            boolean set = false;
            if (appCtx != null) {
                AssetFileDescriptor afd = null;
                try {
                    afd = appCtx.getAssets().openFd(path);
                    mp.setDataSource(afd.getFileDescriptor(), afd.getStartOffset(), afd.getLength());
                    set = true;
                } catch (Throwable ignored) {
                    set = false;
                } finally {
                    if (afd != null) { try { afd.close(); } catch (Throwable ignored) {} }
                }
            }
            if (!set) {
                File f = new File(path);
                if (f.exists()) { mp.setDataSource(path); set = true; }
            }
            if (!set) {
                // 无配乐包不包含配乐资产，静默跳过并记住，避免每次 tick 重试。
                try { mp.release(); } catch (Throwable ignored) {}
                bgmMissing = true;
                bgm = null;
                return;
            }
            mp.setLooping(true);
            mp.setVolume(v, v);
            mp.prepare();
            mp.start();
            bgm = mp;
        } catch (Throwable t) {
            bgm = null;
            bgmMissing = true;
        }
    }

    public static synchronized void stopBgm() {
        if (bgm != null) {
            try { bgm.stop(); } catch (Throwable ignored) {}
            try { bgm.release(); } catch (Throwable ignored) {}
            bgm = null;
        }
    }

    public static synchronized void setBgmVolume(int vol) {
        if (bgm != null) {
            try {
                float v = Math.max(0f, Math.min(1f, vol / 100f));
                bgm.setVolume(v, v);
            } catch (Throwable ignored) {}
        }
    }

    public static synchronized void pauseBgm() {
        paused = true;
        if (sfxTrack != null) { try { sfxTrack.pause(); } catch (Throwable ignored) {} }
        if (bgm != null) {
            try { if (bgm.isPlaying()) bgm.pause(); } catch (Throwable ignored) {}
        }
    }

    public static synchronized void resumeBgm() {
        paused = false;
        if (bgm != null) {
            try { if (!bgm.isPlaying()) bgm.start(); } catch (Throwable ignored) {}
        }
    }

    public static synchronized boolean isBgmPlaying() {
        if (bgmMissing) return true;
        if (bgm == null) return false;
        try { return bgm.isPlaying(); } catch (Throwable t) { return false; }
    }

    public static synchronized void sfx(short[] pcm, int rate, int vol) {
        if (paused || pcm == null || pcm.length == 0 || vol <= 0) return;
        try {
            // 每次音效重建一条静态模式的 AudioTrack：写入整段 PCM 后直接 play。
            // 旧实现用流模式先 pause/flush 再 write/play，短音效在部分机型上写不进去，整段静音。
            if (sfxTrack != null) {
                try { sfxTrack.stop(); } catch (Throwable ignored) {}
                try { sfxTrack.release(); } catch (Throwable ignored) {}
                sfxTrack = null;
            }
            int minBuf = AudioTrack.getMinBufferSize(rate, AudioFormat.CHANNEL_OUT_MONO,
                    AudioFormat.ENCODING_PCM_16BIT);
            int bytes = pcm.length * 2;
            int buf = Math.max(bytes, minBuf);
            buf = (buf + 3) & ~3;
            AudioTrack t = new AudioTrack(AudioManager.STREAM_MUSIC, rate,
                    AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT,
                    buf, AudioTrack.MODE_STATIC);
            if (t.getState() != AudioTrack.STATE_INITIALIZED) {
                try { t.release(); } catch (Throwable ignored) {}
                return;
            }
            t.setVolume(Math.max(0f, Math.min(1f, vol / 100f)));
            int written = t.write(pcm, 0, pcm.length);
            if (written <= 0) {
                try { t.release(); } catch (Throwable ignored) {}
                return;
            }
            t.play();
            sfxTrack = t;
        } catch (Throwable ignored) {}
    }
}
