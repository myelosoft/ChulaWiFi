/* ChulaWiFi: ESP-IDF v6.1.1 (051e4c4eb20) components/wpa_supplicant/esp_supplicant/src/crypto/crypto_mbedtls.c (internal TLS part) (license: see cu_eap_tls/LICENSE-wpa_supplicant.txt).
 * Compiled only when it matches the installed ESP32 core; see cu_eap_tls_select.h */
#include "../../../../cu_eap_tls_select.h"
#if CU_EAP_TLS_USE_IDF61
#include "../../../cu_eap_tls_defs.h"
/*
 * SPDX-FileCopyrightText: 2020-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define MBEDTLS_ALLOW_PRIVATE_ACCESS

#include "esp_system.h"
#include "sdkconfig.h"
#include <errno.h>
#include "../../../src/utils/includes.h"
#include "../../../src/utils/common.h"
#include "../../../src/crypto/crypto.h"
#include "../../../src/crypto/random.h"
#include "../../../src/crypto/sha256.h"

#include "mbedtls/ecp.h"
#include "mbedtls/md.h"
#include "mbedtls/bignum.h"
#include "mbedtls/nist_kw.h"

#include "../../../src/utils/common.h"
#include "utils/wpabuf.h"
#include "../../../src/crypto/dh_group5.h"
#include "../../../src/crypto/md5.h"
#include "../../../src/crypto/sha1.h"
#include "../../../src/crypto/sha256.h"
#include "../../../src/crypto/sha384.h"
#include "../../../src/crypto/aes_wrap.h"
#include "../../../src/crypto/crypto.h"
#include "mbedtls/esp_config.h"

#include "psa/crypto.h"
#include "mbedtls/psa_util.h"

#define WPA_HEX_ERR(err) ((err) < 0 ? "-" : ""), (unsigned int) ((err) < 0 ? -(err) : (err))

#ifdef CONFIG_FAST_PSK
#include "fastpsk.h"
#endif
#ifdef CONFIG_FAST_PBKDF2
#include "fastpbkdf2.h"
#endif

#ifdef CONFIG_TLS_INTERNAL_CLIENT
struct crypto_cipher {
    enum crypto_cipher_alg alg;
    size_t iv_len;
    u8 cbc[16];
    psa_key_id_t key_id;
};

static uint32_t alg_to_psa_cipher(enum crypto_cipher_alg alg)
{
    switch (alg) {
    case CRYPTO_CIPHER_ALG_AES:
    case CRYPTO_CIPHER_ALG_3DES:
    case CRYPTO_CIPHER_ALG_DES:
        return PSA_ALG_CBC_NO_PADDING;
    default:
        break;
    }

    return 0;
}

static uint32_t alg_to_psa_key_type(enum crypto_cipher_alg alg)
{
    switch (alg) {
    case CRYPTO_CIPHER_ALG_AES:
        return PSA_KEY_TYPE_AES;
    case CRYPTO_CIPHER_ALG_3DES:
    case CRYPTO_CIPHER_ALG_DES:
        return PSA_KEY_TYPE_DES;
    default:
        break;
    }

    return 0;
}

static size_t alg_to_block_size(enum crypto_cipher_alg alg)
{
    switch (alg) {
    case CRYPTO_CIPHER_ALG_AES:
        return 16;
    case CRYPTO_CIPHER_ALG_3DES:
    case CRYPTO_CIPHER_ALG_DES:
        return 8;
    default:
        return 0;
    }
}

__attribute__((weak)) struct crypto_cipher *crypto_cipher_init(enum crypto_cipher_alg alg,
                                         const u8 *iv, const u8 *key,
                                         size_t key_len)
{
    struct crypto_cipher *ctx;

    ctx = (struct crypto_cipher *)os_zalloc(sizeof(*ctx));
    if (!ctx) {
        return NULL;
    }

    psa_status_t status;
    psa_key_attributes_t attributes = PSA_KEY_ATTRIBUTES_INIT;
    psa_key_id_t key_id = 0;
    size_t iv_len = alg_to_block_size(alg);

    if (iv_len == 0 || iv == NULL || key == NULL) {
        wpa_printf(MSG_ERROR, "%s: invalid args", __func__);
        goto cleanup;
    }

    psa_set_key_usage_flags(&attributes, PSA_KEY_USAGE_ENCRYPT | PSA_KEY_USAGE_DECRYPT);
    uint32_t psa_alg = alg_to_psa_cipher(alg);
    if (psa_alg == 0) {
        wpa_printf(MSG_ERROR, "%s: invalid cipher algorithm", __func__);
        goto cleanup;
    }
    psa_set_key_algorithm(&attributes, psa_alg);

    uint32_t psa_key_type = alg_to_psa_key_type(alg);
    if (psa_key_type == 0) {
        wpa_printf(MSG_ERROR, "%s: invalid key type", __func__);
        goto cleanup;
    }
    psa_set_key_type(&attributes, psa_key_type);
    psa_set_key_bits(&attributes, key_len * 8);

    status = psa_import_key(&attributes, key, key_len, &key_id);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_import_key failed", __func__);
        goto cleanup;
    }

    psa_reset_key_attributes(&attributes);
    ctx->alg = alg;
    ctx->iv_len = iv_len;
    os_memcpy(ctx->cbc, iv, iv_len);
    ctx->key_id = key_id;

    return ctx;

cleanup:
    if (key_id) {
        psa_destroy_key(key_id);
    }
    psa_reset_key_attributes(&attributes);
    os_free(ctx);
    return NULL;
}

__attribute__((weak)) int crypto_cipher_encrypt(struct crypto_cipher *ctx, const u8 *plain,
                          u8 *crypt, size_t len)
{
    psa_status_t status;
    psa_cipher_operation_t operation = PSA_CIPHER_OPERATION_INIT;
    uint32_t psa_alg;
    size_t output_length = 0, finish_length = 0;

    if (!ctx || !plain || !crypt || ctx->iv_len == 0 || (len % ctx->iv_len)) {
        return -1;
    }
    psa_alg = alg_to_psa_cipher(ctx->alg);

    status = psa_cipher_encrypt_setup(&operation, ctx->key_id, psa_alg);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_encrypt_setup failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        return -1;
    }

    status = psa_cipher_set_iv(&operation, ctx->cbc, ctx->iv_len);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_set_iv failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        psa_cipher_abort(&operation);
        return -1;
    }

    status = psa_cipher_update(&operation, plain, len, crypt, len, &output_length);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_update failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        psa_cipher_abort(&operation);
        return -1;
    }

    status = psa_cipher_finish(&operation, crypt + output_length, len - output_length, &finish_length);
    psa_cipher_abort(&operation);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_finish failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        return -1;
    }

    output_length += finish_length;
    if (output_length != len) {
        wpa_printf(MSG_ERROR, "%s: unexpected output length %u (expected %u)",
                   __func__, (unsigned) output_length, (unsigned) len);
        return -1;
    }

    os_memcpy(ctx->cbc, crypt + len - ctx->iv_len, ctx->iv_len);
    return 0;
}

__attribute__((weak)) int crypto_cipher_decrypt(struct crypto_cipher *ctx, const u8 *crypt,
                          u8 *plain, size_t len)
{
    psa_status_t status;
    psa_cipher_operation_t operation = PSA_CIPHER_OPERATION_INIT;
    uint32_t psa_alg;
    size_t output_length = 0, finish_length = 0;
    u8 next_iv[16];

    if (!ctx || !plain || !crypt || ctx->iv_len == 0 || (len % ctx->iv_len)) {
        return -1;
    }
    psa_alg = alg_to_psa_cipher(ctx->alg);

    os_memcpy(next_iv, crypt + len - ctx->iv_len, ctx->iv_len);

    status = psa_cipher_decrypt_setup(&operation, ctx->key_id, psa_alg);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_decrypt_setup failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        return -1;
    }

    status = psa_cipher_set_iv(&operation, ctx->cbc, ctx->iv_len);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_set_iv failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        psa_cipher_abort(&operation);
        return -1;
    }

    status = psa_cipher_update(&operation, crypt, len, plain, len, &output_length);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_update failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        psa_cipher_abort(&operation);
        return -1;
    }

    status = psa_cipher_finish(&operation, plain + output_length, len - output_length, &finish_length);
    psa_cipher_abort(&operation);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_cipher_finish failed: %s0x%X",
                   __func__, WPA_HEX_ERR((int) status));
        return -1;
    }

    output_length += finish_length;
    if (output_length != len) {
        wpa_printf(MSG_ERROR, "%s: unexpected output length %u (expected %u)",
                   __func__, (unsigned) output_length, (unsigned) len);
        return -1;
    }

    os_memcpy(ctx->cbc, next_iv, ctx->iv_len);
    return 0;
}

__attribute__((weak)) void crypto_cipher_deinit(struct crypto_cipher *ctx)
{
    psa_status_t status;
    status = psa_destroy_key(ctx->key_id);
    if (status != PSA_SUCCESS) {
        wpa_printf(MSG_ERROR, "%s: psa_destroy_key failed", __func__);
    }
    os_free(ctx);
}
#endif

#endif /* CU_EAP_TLS_USE_IDF61 */
