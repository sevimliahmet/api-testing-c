#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include <time.h>

/* ================= CONFIG ================= */
#define BASE_URL "https://jsonplaceholder.typicode.com"
#define MAX_RESPONSE_MS 1000.0   // cevap süresi limiti (ms)
#define TIMEOUT_MS      5000L    // curl timeout (ms)
/* ========================================== */

typedef struct {
    char *data;
    size_t size;
} Buffer;

/* -------- libcurl callback -------- */
static size_t write_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    size_t total = size * nmemb;
    Buffer *buf = (Buffer *)userp;

    char *tmp = realloc(buf->data, buf->size + total + 1);
    if (!tmp) return 0;

    buf->data = tmp;
    memcpy(buf->data + buf->size, contents, total);
    buf->size += total;
    buf->data[buf->size] = '\0';
    return total;
}

/*
  perform_request:
  - method, url, payload
  - expected_status1 (zorunlu)
  - expected_status2 (opsiyonel, yoksa -1 ver)
  - expected_body_substr (opsiyonel, NULL ise body kontrol etme)
*/
static int perform_request(
    const char *test_name,
    const char *method,
    const char *url,
    const char *payload,
    long expected_status1,
    long expected_status2,
    const char *expected_body_substr
) {
    printf("\n=== %s ===\n", test_name);

    CURL *curl = curl_easy_init();
    if (!curl) {
        printf("[FAIL] curl_easy_init failed\n");
        return 1;
    }

    Buffer buf;
    buf.data = (char *)malloc(1);
    buf.size = 0;
    if (!buf.data) {
        printf("[FAIL] malloc failed\n");
        curl_easy_cleanup(curl);
        return 1;
    }
    buf.data[0] = '\0';

    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Accept: application/json");

    if (payload) {
        headers = curl_slist_append(headers, "Content-Type: application/json; charset=utf-8");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload);
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buf);

    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, TIMEOUT_MS);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, TIMEOUT_MS);

    clock_t start = clock();
    CURLcode res = curl_easy_perform(curl);
    clock_t end = clock();

    double ms = (double)(end - start) * 1000.0 / CLOCKS_PER_SEC;

    long status = 0;
    if (res == CURLE_OK) {
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    }

    printf("METHOD: %s\nURL: %s\n", method, url);
    if (payload) printf("REQUEST: %s\n", payload);
    printf("Status Code: %ld\n", status);
    printf("Response Time: %.2f ms\n", ms);
    printf("Response Body (first 300 chars):\n");

    // body preview
    if (buf.data) {
        size_t n = strlen(buf.data);
        if (n > 300) n = 300;
        fwrite(buf.data, 1, n, stdout);
        if (strlen(buf.data) > 300) printf(" ...");
        printf("\n");
    } else {
        printf("<null>\n");
    }

    int fail = 0;

    /* 0) Curl error kontrolü (status=0 durumunun sebebi burada çıkar) */
    if (res != CURLE_OK) {
        printf("[CURL ERROR] %s\n", curl_easy_strerror(res));
        fail = 1;
    }

    /* 1) Status Code kontrolü */
    int status_ok = 0;
    if (status == expected_status1) status_ok = 1;
    if (expected_status2 != -1 && status == expected_status2) status_ok = 1;

    if (!status_ok) {
        if (expected_status2 == -1)
            printf("[FAIL] Status mismatch (expected %ld)\n", expected_status1);
        else
            printf("[FAIL] Status mismatch (expected %ld or %ld)\n", expected_status1, expected_status2);
        fail = 1;
    }

    /* 2) Response body kontrolü (opsiyonel) */
    if (expected_body_substr) {
        if (!buf.data || !strstr(buf.data, expected_body_substr)) {
            printf("[FAIL] Expected value not found in response body: %s\n", expected_body_substr);
            fail = 1;
        }
    }

    /* 3) Response time threshold kontrolü */
    if (ms > MAX_RESPONSE_MS) {
        printf("[FAIL] Response time exceeded limit (%.2f ms > %.2f ms)\n", ms, MAX_RESPONSE_MS);
        fail = 1;
    }

    if (!fail) {
        printf("[PASS] ✅\n");
    } else {
        printf("[FAIL] ❌\n");
    }

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    free(buf.data);

    return fail;
}

int main(void) {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    int fail_count = 0;

    fail_count += perform_request(
        "GET TEST",
        "GET",
        BASE_URL "/posts/1",
        NULL,
        200, -1,
        "\"id\": 1"
    );

    fail_count += perform_request(
        "NEGATIVE GET TEST (expect 404)",
        "GET",
        BASE_URL "/posts/999999",
        NULL,
        404, -1,
        NULL
    );

    fail_count += perform_request(
        "POST TEST",
        "POST",
        BASE_URL "/posts",
        "{ \"title\": \"hello\", \"body\": \"from C\", \"userId\": 1 }",
        201, -1,
        "\"title\": \"hello\""
    );

    fail_count += perform_request(
        "PATCH TEST",
        "PATCH",
        BASE_URL "/posts/1",
        "{ \"title\": \"patched from C\" }",
        200, -1,
        "patched from C"
    );

    // DELETE: JSONPlaceholder bazen 200 bazen 204 dönebiliyor -> ikisini de kabul ediyoruz
    fail_count += perform_request(
        "DELETE TEST",
        "DELETE",
        BASE_URL "/posts/1",
        NULL,
        200, 204,
        NULL
    );

    printf("\n=== TEST SUMMARY ===\n");
    if (fail_count == 0) printf("ALL TESTS PASSED ✅\n");
    else printf("%d TEST(S) FAILED ❌\n", fail_count);

    curl_global_cleanup();
    return fail_count;
}
