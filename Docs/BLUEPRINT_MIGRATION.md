# Blueprint-only RL geçiş planı — UE 5.6

## Durum ve kapsam
Bu plan mevcut main dalındaki SortWorld.h/.cpp ve Blueprint ekran görüntülerine dayanır. Gerçek Blueprint grafikleri henüz oluşturulmamıştır. Özel C++/Python yok; Learning Agents'ın kendi PPO eğiticisi kullanılacak. Eski kaynaklar yalnızca referans. Yeni bağımsız proje BlueprintProject/ altında. Main dalı değiştirilmez.

## 1. Fizik ve sahne
- BP_Robot_RL (Pawn): root olarak collision destekli physics mesh; yalnız XY hareket ve yaw serbest, pitch/roll kilitli. Görsel mesh parçaları NoCollision; fizik simülasyonu kapalı.
- Guide_Left/Right, Guide_Left/Right_Tip, Front_Roller için robot köküne bağlı fiziksel collision proxy'leri oluştur. Root ile tek rijit cisim gibi çalıştığını Chaos ile test et. Guide ve roller temasının mavi bardakla geçerli, yan/arka temasının geçersiz olduğunu ayrı hit/overlap mantığıyla doğrula. Sadece görsel NoCollision parçaları fiziksel yönlendirme sağlamaz.
- BP_Cup_RL (Actor): physics cylinder, mavi/kırmızı seçimi için IsBlue, X/Y hareketi; dönme ve devrilme kısıtları ihtiyaca göre test edilir.
- BP_Goal_RL: box overlap ve mavi işaret. BP_Arena_RL: 1000 x 1000 cm zemin ve dört duvar. Bir üstten kamera.
- BP_Robot_RL değişkenleri: Target, Waste, Goal actor referansları; Origin vector; Throttle, Steer float; MaxSpeed=170 cm/s, MaxTurn=150 deg/s; Steps int; Horizon=360; bHadFrontPush, bWrongContact bool; PrevRobot, PrevGoal, PrevBehind, PrevAlign, LastReward float; Outcome int (0 running, 1 success, 2 failure, 3 timeout).
- ApplyAction(Linear, Angular): iki float clamp [-1,1], Throttle/Steer olarak sakla. Fizik tick'inde forward vector * Throttle * MaxSpeed ile XY hız hedefi, Steer * MaxTurn ile yaw hız hedefi uygula. Z hızını koru. Aynı komutları manuel testte kullan. Mavi bardağa yönelik otomatik yön bulma ekleme.
- ResetEpisode: uygun boş spawn noktalarına teleport; robot ve iki bardakta linear/angular hız sıfırla; ödül geçmişini, sayaçları ve temas flag'lerini sıfırla. Önce kolay hizalanmış başlangıç, sonra rastgelelik.

## 2. Interactor
Parent: Learning Agents Interactor. Eski interactor'da Specify Agent Observation (continuous size 24, scale 1) ve Specify Agent Action (continuous size 2, scale 1) mevcut. Yeni projede bu iki grafiği yeniden oluştur veya sadece bağımsız düğümleri kopyala. Read Observation ve Write Action özel C++ çağrılarıdır, yeni grafikte kullanılmaz.
- Gather Agent Observation: agent id -> Learning Agents Get Agent -> Cast to BP_Robot_RL -> ObserveBP -> Make Continuous Observation (Values) -> Return.
- Perform Agent Action: Get Continuous Action -> başarı ve array length=2 kontrolü -> Get Agent/Cast -> ApplyAction(Values[0], Values[1]); hata durumunda sıfır komut ve teşhis.
- ObserveBP, eski 24 eleman sırasını koruyacaksa aşağıdaki sözleşmeyi uygula. P robot, C mavi bardak, W kırmızı bardak, G hedef, F forward, R right, V robot linear velocity; Rel(Q) = dot(Q,F)/1000, dot(Q,R)/1000; D = XY distance; tüm değerler [-2,2] clamp. Normalize edilmiş değerleri sırayla Make Array'e ver.

| Index | Değer |
|---|---|
| 0–1 | (P-Origin).X/Y /500 |
| 2–3 | F.X, F.Y |
| 4–5 | Rel(C-P) |
| 6–7 | D(C,P)/1000, Target.IsBlue (1/0) |
| 8–9 | Rel(W-P) |
| 10–11 | D(W,P)/1000, Waste.IsBlue (1/0) |
| 12–13 | Rel(G-C) |
| 14 | D(G,C)/1000 |
| 15–16 | Rel(G-P) |
| 17–18 | Rel(C-normalizeXY(G-C)*65-P) |
| 19–20 | dot(V,F)/MaxSpeed, dot(V,R)/MaxSpeed |
| 21 | angular velocity Z in degrees /MaxTurn |
| 22–23 | Rel(Target linear velocity *5) |

Schema aynı olsa bile yeni fizik nedeniyle eski ağırlıkların uyumu garanti değildir. İlk eğitim yeni ağlarla.

## 3. Training environment
Parent: Learning Agents Training Environment. Eski özel fonksiyonlar ReadReward, IsTerminal, IsTimeout, ResetRobot değiştirilir. Her callback agent id üzerinden doğru robotu bulur. Reward ve completion callback sırasına bağımlı olmamak için episode sonucunu karar adımı başına bir kez hesaplayıp cache'le; reset yalnız trainer callback ile yapılır.
- Başarı: mavi bardak hedef içinde ve geçerli ön temas gerçekleşmiş.
- Başarısızlık: yasak gövde teması, kırmızı bardak hedefte, arena sınırı dışında. Ön kol teması veya temas kaybı tek başına terminal değil.
- Timeout: 360 karar adımı, truncation olarak işaretle.
- Önerilen başlangıç ödülü (yeni tasarım, doğrulanmış hiperparametre değil): 0.3*(prevRobotDist-currentRobotDist)/100 + 2*(prevGoalDist-currentGoalDist)/100 - 0.01 per step; gereksiz dönme için |Steer| büyük, ilerleme küçük ise -0.02; başarı +10; başarısızlık -5. Hedefe yaklaşma terimi yalnız gerçek bardak ilerlemesine dayanır. Ödülü debug göster; sabit döngü ödül toplamının pozitif olmamasını test et.

## 4. Manager ve PPO
BP_RobotManager_RL (Actor), Learning Agents Manager component, başlangıç MaxAgentNum=16. Önce tek robotu Add Agent ile kaydet. Make Interactor -> Make Training Environment -> Make Policy -> Make Critic -> Make Shared Memory Training Process -> Make PPO Trainer; dönen nesneleri değişkenlerde tut. Bunlar mevcut kaynakta kullanılan Learning Agents fonksiyon adlarıdır; kesin UE 5.6 pinleri editörde doğrulanmalıdır. Yaklaşık 10 Hz karar, physics tick ayrı; Run Training yalnız bir yerden çalışır. Trainer'ın reset callbacks'ini kullan. Inference ayrı mod; Run Inference, action noise=0. Train/inference/manual birbirini dışlar. Ağ varlıkları ve checkpoint kaydetme eklenti API'siyle, elle tetiklenir; eski Saved ağırlıklarının üzerine yazılmaz.
- Tek arena geçince 4x4 grid, arena başına benzersiz robot/cup/waste/goal referansı ve seed. 1120 cm offset. HUD: gerçek agent count, episode sayısı, başarı oranı, curriculum, mode ve reward.
- Curriculum önerisi: 200 episode penceresinde %80 başarı sonrası zorluğu 0.25 artır; %100'de sabit tut. Gerçek başarının ayrı inference testiyle ölçülmesi gerekir.

## 5. Kabul testleri (henüz çalıştırılmadı)
- [ ] Yeni uproject açılır; özel Source veya Python yok.
- [ ] Blueprint'ler Compile; /Script/RobotLearning veya SortBlueprintLibrary bağımlılığı yok (Reference Viewer).
- [ ] Manuel: ileri, geri, sağ/sol dönüş; robot yerinde takılı değil.
- [ ] Kollar bardakla fiziksel temas eder ve episode sürer; yan/arka yanlış temas terminal.
- [ ] Mavi başarı, kırmızı başarısızlık, timeout ayrı kaydedilir; reset hızları ve flag'leri temizler.
- [ ] Observation 24, action 2; tüm değerler finite; trainer başladığı Output Log'da görünür.
- [ ] PPO reward/episode ilerler; yalnız görsel renk değişimi başarı değil.
- [ ] Kaydedilen ağ ile yeni seed'lerde en az 100 inference episode; gerçek başarı oranını bildir.
- [ ] 16 arena ve curriculum testinden sonra GitHub commit; eski hibrit kaynak ve yedekler final teslim klasörüne dahil edilmez.

Epic başvuru: https://dev.epicgames.com/community/learning/courses/GAR/unreal-engine-learning-agents-5-5/bZnJ/unreal-engine-learning-agents-5-5 (5.5 öğretici; 5.6 arayüz farklarını editörde doğrulayın).
