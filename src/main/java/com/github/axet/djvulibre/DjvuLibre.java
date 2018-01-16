package com.github.axet.djvulibre;

import android.graphics.Bitmap;

import java.io.FileDescriptor;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;

public class DjvuLibre {

    static {
        if (Config.natives) {
            System.loadLibrary("djvulibrejni");
        }
    }

    private long handle;

    FileDescriptor fd;
    FileInputStream is;
    FileChannel fc;

    public static class Page {
        public int width;
        public int height;

        public Page(int w, int h) {
            this.width = w;
            this.height = h;
        }
    }

    public DjvuLibre(FileDescriptor fd) {
        this.fd = fd;
        this.is = new FileInputStream(fd);
        this.fc = this.is.getChannel();
    }

    public int read(byte[] buf, int pos, int len) {
        ByteBuffer bb = ByteBuffer.allocate(len);
        try {
            int r = fc.read(bb);
            bb.get(buf, pos, len);
            return r;
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }

    public long tell() {
        try {
            return fc.position();
        } catch (IOException e) {
            throw new RuntimeException(e);
        }
    }

    public native void create();

    public native String getTitle();

    public native String getAuthor();

    public native int getPagesCount();

    public native Page getPageInfo(int index);

    public native Bitmap renderPage(int index, int sx, int sy, int sw, int sh, int w, int h);

    public native void close();

}
