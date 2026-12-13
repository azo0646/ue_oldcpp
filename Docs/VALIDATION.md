# Doğrulama kontrol listesi

- SETUP.bat: UBT/UHT derleme başarılı olmalı.
- RobotLearning.Generate: 8 Blueprint derlenmeli, L_SortingArena kaydedilmeli; Output Log'da hata olmamalı.
- Manager ArenaCount=1, bRandomize=false, bAutoTrain=false. Play; WASD ile robotu hareket ettir, mavi hedefi fiziksel olarak it, duvarları ve reseti kontrol et.
- Mavi hedef toplama alanına girince success; kırmızı girince failure; 360 karar sonunda timeout beklenir.
- ArenaCount=16, bRandomize=true, TrainingIterations=5, bUseGPU=false. F5. PPO Python süreci ve en az bir gerçek update doğrulanmalı. Eğitim yakınsaması ayrı testtir.
- F6 ile dört sıfırdan büyük snapshot; F7 inference; PIE yeniden başlatınca diskten yükleme. Ağın eğitilmiş olduğu varsayılmamalı.
- Saved/RobotLearning CSV sonuçlarını gerçek loglarla karşılaştır. 100+ ayrı seed inference episode ile performansı ölç.

Bu ortamda gerçek UE testleri yapılmadı. Reflection API isimleri, Blueprint pinleri, fizik davranışı ve snapshot uyumluluğu başlıca risklerdir.
