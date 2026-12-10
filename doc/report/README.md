# Rapor şablonu (Proje 2)

Rapor İngilizce, **kapak dahil en fazla 10 sayfa**. Herkes sadece kendi dosyasını
düzenler; `tools/build_report.py` dosyaları aşağıdaki sırayla birleştirip
`doc/Project_Report.pdf` dosyasını üretir.

## Kim hangi dosyayı yazar

| Dosya | Sahibi | İçerik | Hedef uzunluk |
|---|---|---|---|
| `00_front.md` | Utku | Kapak bilgileri, 1. Problem, 2. Technical background, 3. Architecture, 5. giriş (RQ ve hipotezler) | ~600 kelime + Figure 1 |
| `10_shell.md` | Ahmet | 4.1, 5.1, 6.1, 7.1 (mini-shell, E1, H4) | ~600 kelime + Table 1 |
| `20_dir.md` | Burak | 4.2, 5.2, 6.2, 7.2 (dizin/inode, E2, E3, H3) | ~600 kelime + Table 2, Table 3, Figure 2 |
| `30_fileops.md` | Utku | 4.3, 5.3, 6.3, 7.3 (dosya işlemleri, E4, H1, H2) | ~600 kelime + Table 4, Figure 3, Figure 4 |
| `90_end.md` | Utku | 6.4 test sonuçları, 8. Conclusion | ~300 kelime + Table 5 |

Şartname raporu kişiye göre değil bölüme göre istiyor (Bölüm 9). Bu yüzden her
dosyadaki başlıklar `[4.1]`, `[5.1]` gibi etiketlerle başlıyor. Birleştirirken
aynı numaralı bölümler yan yana gelir:

1, 2, 3 → 4.1, 4.2, 4.3 → 5, 5.1, 5.2, 5.3 → 6.1, 6.2, 6.3, 6.4 → 7.1, 7.2, 7.3 → 8

## Sayfa bütçesi

Toplam yaklaşık 2700 kelime + 5 tablo + 4 şekil, 11 pt yazıyla yaklaşık 9 sayfa
eder; 1 sayfa pay kalır. Kelime hedefini aşmayın: 10 sayfa sınırı kesin.

## Kurallar (şartname Bölüm 6 ve 9)

- Başlıkları ve `[x.y]` etiketlerini değiştirmeyin; birleştirme bunlara göre yapılıyor.
- Tablo ve şekil numaraları yukarıdaki tabloda ayrıldı; başka numara kullanmayın.
  Her tablo ve şekil numaralı ve başlıklı olacak ve metinde en az bir kez anılıp yorumlanacak.
- Her deneyde bağımsız değişkeni, ölçülen değeri ve sabit tutulan koşulları yazın.
- Her hipotez için açık karar: **supported**, **partially supported** ya da **rejected**.
- "Faster" gibi genel ifadeler yerine ölçülen değeri ve olası nedeni yazın.
- Donanım, işletim sistemi ve ölçüm koşulunu belirtmeden genelleme yapmayın.
- Beklenmeyen sonuçları silmeyin; olası nedeniyle yazın. Tekrarlar arasında fark varsa nedenini tartışın.
- Sadece ekran görüntüsü yeterli değil; sayısal sonuçlar tablo olarak verilecek.
- Görseller `doc/<deney>/` altında dursun (ör. `../e4/fig_buffer_size.svg`).
- Her `<!-- ... -->` yorumu yazacaklarınızı hatırlatan nottur; bölümü yazınca silin.

## PDF üretimi

Depo kökünden `python3 doc/report/tools/build_report.py` (pandoc ve Chrome/Chromium
gerekir). Betik `[x.y]` etiketlerine göre sıralar, HTML yorumlarını atar, kapağı ayrı
sayfaya koyar ve tablo/şekil başlıklarını içerikleriyle aynı sayfada tutar. Bir
bölüm değişirse PDF yeniden üretilip sayfa sayısı (en fazla 10) kontrol edilmeli.
