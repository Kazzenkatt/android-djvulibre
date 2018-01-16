#include <jni.h>
#include <stdlib.h>
#include <stdio.h>

#include <DjVuFile.h>
#include <DjVuImage.h>
#include <DjVmDir.h>
#include <DjVuNavDir.h>
#include <ByteStream.h>
#include <DjVuDocument.h>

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
        this->methodRead = env->GetMethodID(cls, "read", "([BII)I");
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
        return (size_t) env->CallIntMethod(thiz, methodRead, buffer, sz);
    }

    virtual long tell(void) const {
        return env->CallIntMethod(thiz, methodTell);
    }
};

typedef struct {
    JavaInputStream *is;
    GP<DjVuDocument> doc;
} djvu, *djvu_t;

extern "C" {

JNIEXPORT void JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_create(JNIEnv *env, jobject thiz, jobject is) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");

    djvu_t djvu = new ::djvu();
    env->SetLongField(thiz, fid, (jlong) djvu);

    djvu->is = new JavaInputStream(env, is);
    djvu->doc = DjVuDocument::create(GP<ByteStream>(djvu->is));
    if (!djvu->doc) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "doc null");
        return;
    }
}

JNIEXPORT jint JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getPagesCount(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    return djvu->doc->wait_get_pages_num();
}

JNIEXPORT jstring JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getTitle(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    return env->NewStringUTF("");
}

JNIEXPORT jstring JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getAuthor(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    return env->NewStringUTF("");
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
    jmethodID c = env->GetMethodID(pageClass, "<init>", "II(V)");
    if (c == NULL) {
        jclass class_rex = env->FindClass("java/lang/RuntimeException");
        env->ThrowNew(class_rex, "Unable to create page");
        return NULL;
    }
    return env->NewObject(pageClass, c, image->get_width(), image->get_height());
}

JNIEXPORT jobject JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_renderPage(JNIEnv *env, jobject thiz,
                                                    jint pageIndex, jint sx, jint sy, jint sw,
                                                    jint sh, jint w, jint h) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);

    jclass bitmapConfig = env->FindClass("android/graphics/Bitmap$Config");
    jfieldID rgba8888FieldID = env->GetStaticFieldID(bitmapConfig, "ARGB_8888",
                                                     "Landroid/graphics/Bitmap$Config;");
    jobject rgba8888Obj = env->GetStaticObjectField(bitmapConfig, rgba8888FieldID);

    jclass bitmapClass = env->FindClass("android/graphics/Bitmap");
    jmethodID createBitmapMethodID = env->GetStaticMethodID(bitmapClass, "createBitmap",
                                                            "(IILandroid/graphics/Bitmap$Config;)Landroid/graphics/Bitmap;");
    jobject bitmapObj = env->CallStaticObjectMethod(bitmapClass, createBitmapMethodID, w, h,
                                                    rgba8888Obj);

    jmethodID setPixelsMid = env->GetMethodID(bitmapClass, "setPixel", "(III)V");

    GP<DjVuImage> image = djvu->doc->get_page(pageIndex);

    GRect src = GRect(sx, sy, sw, sh);
    GRect dst = GRect(0, 0, w, h);
    GP<GPixmap> bm = image->get_pixmap(src, dst);

    int outlen = bm->rows() * bm->columns();
    jbyteArray ret = env->NewByteArray(outlen);
    for (int y = 0; y < bm->rows(); y++) {
        for (int x = 0; x < bm->columns(); x++) {
            GPixel p = (*bm)[y][x];
            env->CallVoidMethod(bitmapObj, setPixelsMid, x, y, (p.r << 16) | (p.g << 8) | p.b);
        }
    }

    return ret;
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

}
