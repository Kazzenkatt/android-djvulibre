#include <jni.h>
#include <stdlib.h>
#include <stdio.h>

#include <DjVuFile.h>
#include <DjVuImage.h>
#include <DjVmDir.h>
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
        this->methodRead = env->GetMethodID(cls, "read", "(I)[BII");
        if (this->methodRead == NULL) {
            jclass class_rex = env->FindClass("java/lang/RuntimeException");
            env->ThrowNew(class_rex, "Unable to find read");
            return;
        }
        this->methodTell = env->GetMethodID(cls, "tell", "(J)");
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
    DjVuDocument *doc;
} djvu, *djvu_t;

JNIEXPORT void JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_create(JNIEnv *env, jobject thiz, jobject is) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");

    djvu_t djvu = new ::djvu();
    env->SetLongField(thiz, fid, (jlong) djvu);

    djvu->is = new JavaInputStream(env, is);
    djvu->doc = DjVuDocument::create(GP<ByteStream>(djvu->is));
}

JNIEXPORT jint JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getPagesCount(JNIEnv *env, jobject thiz) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    return djvu->doc->wait_get_pages_num();
}


JNIEXPORT jobject JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_getPageInfo(JNIEnv *env, jobject thiz, jint pageIndex) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);
    GP<DjVuImage> image = djvu->doc->get_page(pageIndex);

    jclass pageClass = env->FindClass("com/github/axet/DjvuLibre$Page");
    jmethodID c = env->GetMethodID(pageClass, "<init>", "void(V)");
    jobject o = env->NewObject(pageClass, c);
    jfieldID w = env->GetFieldID(cls, "width", "I");
    env->SetLongField(o, w, image->get_width());
    jfieldID h = env->GetFieldID(cls, "height", "I");
    env->SetLongField(o, h, image->get_height());
    return o;
}

JNIEXPORT jbyteArray JNICALL
Java_com_github_axet_djvulibre_DjvuLibre_renderPage(JNIEnv *env, jobject thiz,
                                                    jint pageIndex, jint sx, jint sy, jint sw, jint sh, jint w, jint h) {
    jclass cls = env->GetObjectClass(thiz);
    jfieldID fid = env->GetFieldID(cls, "handle", "J");
    djvu_t djvu = (djvu_t) env->GetLongField(thiz, fid);

    GP<DjVuImage> image = djvu->doc->get_page(pageIndex);

    GRect src = GRect(sx, sy, sw, sh);
    GRect dst = GRect(0, 0, w, h);
    GP<GPixmap> bm = image->get_pixmap(src, dst);

    int outlen = bm->rows() * bm->columns();
    jbyte *out = new jbyte[outlen];
    jbyteArray ret = env->NewByteArray(outlen);
    for (int y = 0; y < bm->rows(); y++) {
        for (int x = 0; x < bm->columns(); x++) {
            GPixel p = (*bm)[y][x];
            out[y * bm->columns() + x] = (p.r << 16) | (p.g << 8) | p.b;
        }
    }
    env->SetByteArrayRegion(ret, 0, outlen, out);
    delete[]out;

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
