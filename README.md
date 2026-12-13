# Robot Learning UE 5.6 — yeniden oluşturulan kaynak paket

Önceki ZIP kaybolduğu için önceki mesajlardaki kaynak kod esas alınarak yeniden oluşturuldu; orijinalin birebir kopyası değildir. Unreal Editor bu ortamda yoktur. UBT/UHT, Blueprint derleme, PIE ve PPO testi yapılmamıştır. Bu paket tamamen Blueprint-only değil; Blueprint grafikleri ve BlueprintCallable C++ runtime hibritidir. Önceden oluşturulmuş .uasset/.umap ve eğitilmiş ağ içermez.

## Windows kurulum

1. ZIP'i kısa bir klasöre çıkar (örn. C:\UE\RobotLearning56).
2. Epic Games Launcher üzerinden UE 5.6/5.6.1 ve Visual Studio 2022 C++ Game Development workload (MSVC, Windows SDK) kurulu olmalı.
3. SETUP.bat çalıştır. UBT editor modülünü derler ve editörü açar; hata varsa ilk hata satırını ve logu sakla.
4. Window > Output Log bölümünün komut alanında `RobotLearning.Generate` yaz. Sekiz Blueprint ve L_SortingArena map'inin oluşması amaçlanır. `ROBOTLEARNING_GENERATION_OK` görülmeden devam etme.
5. Harita açıldıktan sonra Play. Arena çalışma anında üretilir. Klavye odağı için oyun penceresine tıkla.

| Tuş | İşlev |
|---|---|
| WASD | Robot 0 manuel kontrol |
| R | Episode reset (manuel) |
| F5 | PPO başlat |
| F6 | Dört ağ snapshot kaydet |
| F7 | Inference |
| F8 | Manuel moda geç |

## Tasarım

16 bağımsız 10×10 m arena (1–64 ayarlanabilir), Chaos fizik, mavi hedef, kırmızı atık, toplama bölgesi, üstten kamera, seed ile rastgele başlangıçlar. 24 observation, 2 continuous action, yaklaşık 10 Hz karar ve 60 Hz fizik. Horizon 360. PPO Learning Agents, interactor, critic, policy, training environment ve shared memory communicator bağlantısı. CPU varsayılanı. Eğitim iterasyonu kısa smoke test için 5 olarak ayarlandı; daha uzun eğitim için BP_RobotManager ayrıntılarından artırılabilir.

Üretilmesi hedeflenen varlıklar: BP_Arena, BP_ROBOT, BP_Cup, BP_WasteCup, BP_Goal, BP_RobotInteractor (4 callback), BP_RobotTrainingEnv (3 callback), BP_RobotManager (BeginPlay/Tick). Blueprint generator reflection/pin adları UE 5.6 gerçek kurulumunda doğrulanmalıdır. Hata halinde logları saklayın. Yarım üretilmiş asset'leri temiz kaynak kopyasından yeniden oluşturun.

Saved/RobotLearning altında episode CSV ve Networks altında dört snapshot hedeflenir. Kaydedilmiş ağırlıklar öğrenme kanıtı değildir. Hiç gerçek eğitim sonucu yoktur. Manuel mod otonom öğrenme değildir. Başarı tek mavi hedefin teslimidir, çoklu hedef sıralama uygulanmamıştır. Renk gerçek kamera ile değil IsBlue simülasyon metadata'sı ile bilinir. Nesneler stilize silindirlerdir. Temas cezası mesafe tahminiyle uygulanır.

Docs/VALIDATION.md dosyasındaki acceptance testleri yapılmadan teslim edilmiş final proje sayılmaz.
