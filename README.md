# API Testing in C (libcurl)

Bu proje, C dili ve **libcurl** kullanarak basit bir API test koşucusu (test runner) örneği sunar.
Amaç; REST endpoint’lerine istek atıp, sonuçları otomatik doğrulamak ve test özetini ekrana basmaktır.

## Özellikler
- HTTP istekleri: **GET, POST, PATCH, DELETE**
- **Pozitif testler** (başarılı senaryolar)
- **Negatif testler** (hatalı URL / beklenen hata kodu)
- **HTTP Status Code doğrulama** (örn: 200, 201, 404)
- Basit **response body kontrolü** (string arama)
- **Response time ölçümü** (ms)
- Test sonunda **Test Summary** ve uygun **exit code**
  - Tüm testler geçtiyse `0`
  - En az bir test kaldıysa `1`

## Gereksinimler
- macOS / Linux
- `gcc` veya `clang`
- `libcurl`

macOS için (Homebrew):
```bash
brew install curl

derleme için:

make test

temizlik  için:

make clean

Test Senaryoları

GET test: geçerli endpoint -> 200

Negative GET test: geçersiz endpoint -> 404

POST test: yeni kayıt oluşturma -> 201

PATCH test: kayıt güncelleme -> (API davranışına göre 200/204)

Negative PATCH test: geçersiz endpoint -> 404

DELETE test: kayıt silme -> (API davranışına göre 200/204)

# api-testing-c
