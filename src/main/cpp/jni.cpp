#include <jni.h>
#include <stdlib.h>
#include <stdio.h>

#include <android/log.h>
#include <DjVuFile.h>
#include <DjVuImage.h>
#include <DjVmDir.h>
#include <DjVuNavDir.h>
#include <ByteStream.h>
#include <DjVuDocument.h>
#include <ddjvuapi.h>
#include <DjVmNav.h>
#include <GBitmap.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/bitmap.h>

class JavaInputStream : public ByteStream {
    JNIEnv *env;
    jmethodID methodRead;
    jmethodID methodTell;
    jobject thiz;

public:
    JavaInputStream(JNIEnv *env, jobject thiz) {
        this->env = env;
        this->thiz = thiz;
        jclass cls = env->GetObjectClass(thiz);
        this->methodRead = env->GetMethodID(cls, "read", "(I)[B");
        if (this->methodRead == NULL) {
            jclass class_rex = env->FindClass("java/lang/RuntimeException");
            env->ThrowNew(class_rex, "Unable to find read");
            return;
        }
        this->methodTell = env->GetMethodID(cls, "tell", "()J");
        if (this->methodTell == NULL) {
            jclass class_rex = env->FindClass("java/lang/RuntimeException");
            env->ThrowNew(class_rex, "Unable to find tell");
            return;
        }
    }

    ~JavaInputStream() {
    }

    virtual size_t read(void *buffer, size_t sz) {
        jbyteArray ret = (jbyteArray) env->CallObjectMethod(thiz, methodRead, sz);
        if (ret == NULL)
            return 0;
        jint l = env->GetArrayLength(ret);
        env->GetByteArrayRegion(ret, 0, l, (jbyte *) buffer);
        env->DeleteLocalRef(ret);
        return (size_t) l;
    }

    virtual long tell(void) const {
        return env->CallIntMethod(thiz, methodTell);
    }
};

typedef struct {
    GP<DjVuDocument> doc;
} djvu, *djvu_t;

static void
fmt_convert_row(unsigned char *p, unsigned char g[256][4], int w, jint *buf) {
    while (--w >= 0) {
        int a = 255;
        buf[0] = (a << 24) | (g[*p][2] << 16) | (g[*p][1] << 8) | (g[*p][0]);
        buf += 1;
        p += 1;
    }
}

static void
fmt_convert(GBitmap *bm, jint *buffer, int rowsize) {
    int w = bm->columns();
    int h = bm->rows();
    int m = bm->get_grays();
    // Gray levels
    int i;
    unsigned char g[256][4];
    const GPixel &wh = GPixel::WHITE;
    for (i = 0; i < m; i++) {
        g[i][0] = wh.b - (i * wh.b + (m - 1) / 2) / (m - 1);
        g[i][1] = wh.g - (i * wh.g + (m - 1) / 2) / (m - 1);
        g[i][2] = wh.r - (i * wh.r + (m - 1) / 2) / (m - 1);
        g[i][3] = (5 * g[i][2] + 9 * g[i][1] + 2 * g[i][0]) >> 4;
    }
    for (i = m; i < 256; i++)
        g[i][0] = g[i][1] = g[i][2] = g[i][3] = 0;

    for (int r = h - 1; r >= 0; r--, buffer += rowsize)
        fmt_convert_row((*bm)[r], g, w, buffer);
}

extern "C" {

JNIEXPORT void JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_create(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");

    djvu_t djvu = new ::djvu();
    env->SetLongField(thiz, fid, (jlong) djvu);

    GP<ByteStream> b = GP<ByteStream>(new JavaInputStream(env, thiz));
    if (env->ExceptionOccurred() != NULL)
        return;
    djvu->doc = DjVuDocument::create(b);
    if (!djvu->doc) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "doc null");
        return;
    }
    djvu->doc->wait_get_pages_num(); // wait until doc loaded
}

JNIEXPORT jint JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getPagesCount(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    return djvu->doc->get_pages_num();
}

JNIEXPORT jstring JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getTitle(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    GP<DjVmDir::File> file = djvu->doc->get_djvm_dir()->get_shared_anno_file();
    if (!file)
        return NULL;
    const GUTF8String id = file->get_load_name();
    GP<DjVuFile> df = djvu->doc->get_djvu_file(id);
    if (!df)
        return NULL;
    GP<ByteStream> bs = df->get_anno();
    if (!bs)
        return NULL;
    GP<DjVuAnno> anno = DjVuAnno::create();
    anno->decode(bs);
    const GUTF8String str = anno->ant->metadata["Title"];
    return env->NewStringUTF((const char *) str);
}

JNIEXPORT jstring JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getAuthor(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    GP<DjVmDir> dir = djvu->doc->get_djvm_dir();
    GP<DjVmDir::File> file = dir->get_shared_anno_file();
    if (!file)
        return NULL;
    const GUTF8String &id = file->get_load_name();
    GP<DjVuFile> df = djvu->doc->get_djvu_file(id);
    if (!df)
        return NULL;
    GP<ByteStream> bs = df->get_anno();
    if (!bs)
        return NULL;
    GP<DjVuAnno> anno = DjVuAnno::create();
    anno->decode(bs);
    const GUTF8String str = anno->ant->metadata["Author"];
    return env->NewStringUTF((const char *) str);
}

JNIEXPORT jobject JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getPageInfo(JNIEnv *env, jobject thiz, jint pageIndex) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    GP<DjVuImage> image = djvu->doc->get_page(pageIndex);
    if (!image) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "image null");
        return NULL;
    }
    jclass pageClass = env->FindClass("com/github/axet/djvulibre/DjvuLibre$Page");
    if (pageClass == NULL) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to find page class");
        return NULL;
    }
    jmethodID c = env->GetMethodID(pageClass, "<init>", "(III)V");
    if (c == NULL) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to create page");
        return NULL;
    }
    return env->NewObject(pageClass, c, image->get_width(), image->get_height(), image->get_dpi());
}

JNIEXPORT void JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_renderPage(JNIEnv *env, jobject thiz, jobject bm,
                                                    jint pageIndex, jint sx, jint sy, jint sw,
                                                    jint sh, int dx, int dy, int dw, int dh) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);

    GP<DjVuImage> image = djvu->doc->get_page(pageIndex);
    if (!image) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to create image");
        return;
    }
    image->wait_for_complete_decode();
    if (!image->get_info()) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to get image info");
        return;
    }

    AndroidBitmapInfo info;
    int ret;
    if ((ret = AndroidBitmap_getInfo(env, bm, &info)) < 0) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, strerror(ret * -1));
        return;
    }

    if (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 &&
        info.format != ANDROID_BITMAP_FORMAT_RGB_565) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "not supported format");
        return;
    }

    int *buf;
    if ((ret = AndroidBitmap_lockPixels(env, bm, (void **) &buf)) != 0) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, strerror(ret * -1));
        return;
    }

    GRect all = GRect(sx, sy, sw, sh);
    GRect dst = GRect(dx, dy, dw, dh);

    GP<GPixmap> pm = image->get_pixmap(dst, all);
    if (pm) {
        int w = pm->columns();
        int h = pm->rows();

        for (int y = 0; y < h; y++) {
            GPixel *row = (*pm)[y];
            for (int x = 0; x < w; x++) {
                GPixel p = row[x];
                int a = 255;
                int yy = h - y - 1;
                buf[yy * w + x] = (a << 24) | (p.r << 16) | (p.g << 8) | (p.b);
            }
        }
    } else {
        GP<GBitmap> bm = image->get_bitmap(dst, all);
        if (bm) {
            int w = bm->columns();
            int h = bm->rows();
            fmt_convert(bm, buf, w);
        }
    }
    AndroidBitmap_unlockPixels(env, bm);
}

JNIEXPORT void JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_close(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    delete djvu;
    env->SetLongField(thiz, fid, 0);
    return;
}

JNIEXPORT jobject JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getBookmarks(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    GP<DjVmNav> nav = djvu->doc->get_djvm_nav();
    jclass pageClass = env->FindClass("com/github/axet/djvulibre/DjvuLibre$Bookmark");
    if (pageClass == NULL) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to find page class");
        return NULL;
    }
    jmethodID c = env->GetMethodID(pageClass, "<init>", "(ILjava/lang/String;I)V");
    if (c == NULL) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to create page");
        return NULL;
    }
    if (!nav)
        return 0;
    int count = nav->getBookMarkCount();
    jobjectArray ar = (jobjectArray) env->NewObjectArray(count, pageClass, 0);
    int *childs = new int[count];
    childs[0] = count;
    int level = 0;
    for (int i = 0; i < count; i++) {
        GP<DjVmNav::DjVuBookMark> entry;
        nav->getBookMark(entry, i);
        GURL url;
        for (const char *ptr = entry->url; *ptr; ptr++) {
            if (*ptr == '#') {
                ptr++;
                url = GURL::UTF8(ptr, djvu->doc->get_init_url());
                break;
            }
        }
        if (!url.is_valid())
            url = GURL::UTF8(entry->url, djvu->doc->get_init_url());
        int page = djvu->doc->url_to_page(url);
        jobject title = env->NewStringUTF((const char *) (entry->displayname));
        jobject bm = env->NewObject(pageClass, c, level, title, page);
        env->SetObjectArrayElement(ar, i, bm);
        childs[level]--;
        if (childs[level] <= 0)
            level--;
        if (entry->count > 0) {
            level++;
            childs[level] = entry->count;
        }
    }
    delete[] childs;
    return ar;
}

}
