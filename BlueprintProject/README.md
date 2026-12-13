# RobotLearningBP — Blueprint geçişi (başlangıç)

Durum: UE 5.6 için temiz proje tanımı ve dört orijinal materyal. Harita, Pawn, interactor, environment ve eğitim grafikleri henüz oluşturulmadı. Unreal Editor ile açılış, derleme ve eğitim test edilmedi. Bu klasör bitmiş bir proje değildir. Üst dizindeki eski hibrit proje yalnızca geçiş referansıdır; teslim edilecek proje bu alt klasör olacaktır.

`RobotLearningBP.uproject` dosyasını UE 5.6 ile açın. Learning Agents etkin. Özel Source modülü ve kullanıcı tarafından yazılmış Python yok. Eklentinin dahili eğitim altyapısı ayrı konudur.

Eski robotu ve görsel bileşenlerini üst dizindeki eski projede açın. Blueprint editöründe Body ve Nose gibi inherited bileşenleri değil, kullanıcı eklediği görsel bileşenleri kopyalayın. Yeni Pawn için gerekli kök ve collision bileşenlerini yeniden oluşturun. Eski haritayı veya C++ parent bağımlı Blueprint dosyalarını doğrudan taşımayın. Material asset yolları /Game/RobotLearning/Materials altında korunmuştur.

Ayrıntılı plan: ../Docs/BLUEPRINT_MIGRATION.md. Önce tek arena, sonra 16 arena. Eski ağ snapshot'ları yeni projeye otomatik bağlanmayacak; schema ve politika uyumluluğu doğrulanmadan kullanılmayacak.
