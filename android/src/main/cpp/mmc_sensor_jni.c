#include "mmc_sensor.h"
#include <jni.h>
#include <stdint.h>
#include <string.h>

static void fill_out_fields(JNIEnv *env, jintArray outFields, const mmc_sensor_reading_t *r)
{
    jint buf[6];
    buf[0] = (jint)r->valid_mask;
    buf[1] = (jint)r->model;
    buf[2] = (jint)r->temperature_centi;
    buf[3] = (jint)r->humidity_centi;
    buf[4] = (jint)r->battery_mv;
    buf[5] = (jint)r->battery_pct;
    (*env)->SetIntArrayRegion(env, outFields, 0, 6, buf);
}

JNIEXPORT jint JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeApiVersion(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return (jint)mmc_sensor_api_version();
}

JNIEXPORT jstring JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeModelName(JNIEnv *env, jclass clazz, jint model)
{
    (void)clazz;
    const char *name = mmc_sensor_model_name((uint16_t)model);
    return (*env)->NewStringUTF(env, name ? name : "UNKNOWN");
}

JNIEXPORT jint JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeDecoderSize(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return (jint)sizeof(mmc_sensor_decoder_t);
}

JNIEXPORT void JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeDecoderInit(
    JNIEnv *env, jclass clazz, jbyteArray ctxBytes)
{
    (void)clazz;
    if (!ctxBytes || (*env)->GetArrayLength(env, ctxBytes) < (jsize)sizeof(mmc_sensor_decoder_t)) {
        return;
    }
    mmc_sensor_decoder_t ctx;
    mmc_sensor_decoder_init(&ctx);
    (*env)->SetByteArrayRegion(env, ctxBytes, 0, (jsize)sizeof(mmc_sensor_decoder_t), (const jbyte *)&ctx);
}

JNIEXPORT jboolean JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeParseAdv(
    JNIEnv *env, jclass clazz, jbyteArray adData, jintArray outFields)
{
    (void)clazz;
    if (!adData || !outFields || (*env)->GetArrayLength(env, outFields) < 6) {
        return JNI_FALSE;
    }
    jsize len = (*env)->GetArrayLength(env, adData);
    if (len <= 0) {
        return JNI_FALSE;
    }
    jbyte *bytes = (*env)->GetByteArrayElements(env, adData, NULL);
    if (!bytes) {
        return JNI_FALSE;
    }
    mmc_sensor_reading_t reading;
    bool ok = mmc_sensor_parse_adv((const uint8_t *)bytes, (size_t)len, &reading);
    (*env)->ReleaseByteArrayElements(env, adData, bytes, JNI_ABORT);
    if (!ok) {
        return JNI_FALSE;
    }
    fill_out_fields(env, outFields, &reading);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL
Java_com_zenmeasure_mmcsensor_MmcSensorBridge_nativeDecoderFeed(
    JNIEnv *env,
    jclass clazz,
    jbyteArray ctxBytes,
    jbyteArray addr7Bytes,
    jbyteArray adData,
    jlong nowMs,
    jintArray outFields)
{
    (void)clazz;
    if (!ctxBytes || !adData || !outFields ||
        (*env)->GetArrayLength(env, ctxBytes) < (jsize)sizeof(mmc_sensor_decoder_t) ||
        (*env)->GetArrayLength(env, outFields) < 6) {
        return JNI_FALSE;
    }
    jsize adLen = (*env)->GetArrayLength(env, adData);
    if (adLen <= 0) {
        return JNI_FALSE;
    }

    mmc_sensor_decoder_t ctx;
    (*env)->GetByteArrayRegion(env, ctxBytes, 0, (jsize)sizeof(mmc_sensor_decoder_t), (jbyte *)&ctx);

    uint8_t addr7[7];
    const uint8_t *addrPtr = NULL;
    if (addr7Bytes && (*env)->GetArrayLength(env, addr7Bytes) == 7) {
        (*env)->GetByteArrayRegion(env, addr7Bytes, 0, 7, (jbyte *)addr7);
        addrPtr = addr7;
    }

    jbyte *bytes = (*env)->GetByteArrayElements(env, adData, NULL);
    if (!bytes) {
        return JNI_FALSE;
    }
    mmc_sensor_reading_t reading;
    bool ok = mmc_sensor_decoder_feed(
        &ctx, addrPtr, (const uint8_t *)bytes, (size_t)adLen, (uint64_t)nowMs, &reading);
    (*env)->ReleaseByteArrayElements(env, adData, bytes, JNI_ABORT);

    (*env)->SetByteArrayRegion(env, ctxBytes, 0, (jsize)sizeof(mmc_sensor_decoder_t), (const jbyte *)&ctx);
    if (!ok) {
        return JNI_FALSE;
    }
    fill_out_fields(env, outFields, &reading);
    return JNI_TRUE;
}
