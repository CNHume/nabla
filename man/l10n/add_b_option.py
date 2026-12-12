#!/usr/bin/env python3
"""Fill the two -B-related messages for every locale (one-time migration).

Adds translations of the -B option description (section:options/entry:B) and
the SEE ALSO "authoritative list" paragraph (section:see_also/paragraph:3) to
the 27 legacy locales imported from po4a.  es_ES and en_GB already cover them.
"""

from __future__ import annotations

import json

from common import REFERENCE_LOCALE, STORE, path_key, utcnow, write_store

OPT_B = [{"type": "section", "name": "options"}, {"type": "entry", "name": "B"}]
SEE_ALSO = [{"type": "section", "name": "see_also"}, {"type": "paragraph", "name": "3"}]

TRANSLATIONS: dict[str, dict[str, str]] = {
    "am": {
        "optionB": "25ቱን የዩኒኮድ White_Space ኮድ ነጥቦች ችላ ይበሉ። ተከታታይ ክፍተቶችን እንደ B<-b> ወደ ነጠላ ክፍተቶች ያዋህዱ፤ ይህ አማራጭ የሚያካትተው ነው። የጽሑፍ ሁነታን ይጠይቃል (-T, -F, ወይም -Q)።",
        "seeAlso": "በ B<-B> የሚታለፉት 25ቱ የዩኒኮድ White_Space ኮድ ነጥቦች ሥልጣናዊ ዝርዝር የዩኒኮድ የቁምፊ ዳታቤዝ White_Space ባሕርይ ነው፦ E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ar": {
        "optionB": "تجاهل نقاط ترميز Unicode White_Space الخمس والعشرين. ادمج التتابعات في مسافات مفردة كما هو الحال مع B<-b>، وهو ما يقتضيه هذا الخيار. يتطلب وضع النص (-T أو -F أو -Q).",
        "seeAlso": "القائمة المرجعية لنقاط ترميز Unicode White_Space الخمس والعشرين التي يتجاهلها B<-B> هي خاصية White_Space في قاعدة بيانات رموز يونيكود: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "bn": {
        "optionB": "২৫টি ইউনিকোড White_Space কোড পয়েন্ট উপেক্ষা করে। B<-b>-এর মতো রানগুলিকে একক স্পেসে ঘনীভূত করে, যা এই বিকল্পটি বোঝায়। টেক্সট মোড প্রয়োজন (-T, -F, বা -Q)।",
        "seeAlso": "B<-B> দ্বারা উপেক্ষিত ২৫টি ইউনিকোড White_Space কোড পয়েন্টের প্রামাণিক তালিকা হলো ইউনিকোড ক্যারেক্টার ডেটাবেসের White_Space বৈশিষ্ট্য: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "cs": {
        "optionB": "Ignoruje 25 kódových bodů Unicode White_Space. Slučuje souvislé úseky bílých znaků do jednotlivých mezer jako u B<-b>, které tato volba zahrnuje. Vyžaduje textový režim (-T, -F nebo -Q).",
        "seeAlso": "Závazným seznamem 25 kódových bodů Unicode White_Space ignorovaných volbou B<-B> je vlastnost White_Space v databázi znaků Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "de": {
        "optionB": "Ignoriert die 25 Unicode White_Space-Codepunkte.  Verdichtet Folgen zu einzelnen Leerzeichen wie bei B<-b>, was diese Option impliziert.  Erfordert den Textmodus (-T, -F oder -Q).",
        "seeAlso": "Die maßgebliche Liste der 25 von B<-B> ignorierten Unicode White_Space-Codepunkte ist die White_Space-Eigenschaft der Unicode-Zeichendatenbank: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "el": {
        "optionB": "Αγνοεί τα 25 σημεία κώδικα Unicode White_Space. Συμπυκνώνει τις ακολουθίες σε μεμονωμένα κενά όπως και με το B<-b>, το οποίο συνεπάγεται αυτή η επιλογή. Απαιτεί λειτουργία κειμένου (-T, -F ή -Q).",
        "seeAlso": "Η αυθεντική λίστα των 25 σημείων κώδικα Unicode White_Space που αγνοούνται από το B<-B> είναι η ιδιότητα White_Space της Βάσης Δεδομένων Χαρακτήρων Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "fa": {
        "optionB": "نقاط کد ۲۵گانهٔ Unicode White_Space را نادیده بگیرید. توالی‌های فاصله را همانند B<-b> به فاصله‌های تکی فشرده کنید؛ این گزینه مستلزم آن است. به حالت متنی نیاز دارد (-T، -F، یا -Q).",
        "seeAlso": "فهرست معتبر نقاط کد ۲۵گانهٔ Unicode White_Space که توسط B<-B> نادیده گرفته می‌شوند، ویژگی White_Space در پایگاه دادهٔ نویسه‌های Unicode است: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "fr": {
        "optionB": "Ignorer les 25 points de code Unicode White_Space. Condenser les séquences d'espaces en espaces simples comme avec B<-b>, ce que cette option implique. Nécessite le mode texte (-T, -F ou -Q).",
        "seeAlso": "La liste de référence des 25 points de code Unicode White_Space ignorés par B<-B> est la propriété White_Space de la base de données de caractères Unicode : E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "hi": {
        "optionB": "25 यूनिकोड White_Space कोड बिंदुओं की उपेक्षा करें। रनों को एकल रिक्त स्थानों में संघनित करें, जैसा कि B<-b> के साथ होता है, जिसे यह विकल्प अंतर्निहित रूप से लागू करता है। इसके लिए पाठ मोड (-T, -F, या -Q) आवश्यक है।",
        "seeAlso": "B<-B> द्वारा उपेक्षित 25 यूनिकोड White_Space कोड बिंदुओं की प्रामाणिक सूची यूनिकोड कैरेक्टर डेटाबेस की White_Space प्रॉपर्टी है: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "id": {
        "optionB": "Abaikan 25 titik kode Unicode White_Space. Padatkan rentetan menjadi spasi tunggal seperti B<-b>, yang tersirat oleh opsi ini. Memerlukan mode teks (-T, -F, atau -Q).",
        "seeAlso": "Daftar otoritatif dari 25 titik kode Unicode White_Space yang diabaikan oleh B<-B> adalah properti White_Space pada Basis Data Karakter Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "it": {
        "optionB": "Ignora i 25 punti di codice Unicode White_Space. Condensa le sequenze in spazi singoli come con B<-b>, che questa opzione implica. Richiede la modalità testo (-T, -F o -Q).",
        "seeAlso": "L'elenco autorevole dei 25 punti di codice Unicode White_Space ignorati da B<-B> è la proprietà White_Space del database dei caratteri Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ja": {
        "optionB": "25 個の Unicode White_Space コードポイントを無視します。空白の連なりを B<-b> と同様に単一のスペースに圧縮します (このオプションは B<-b> を包含します)。テキストモード (-T、-F、または -Q) が必要です。",
        "seeAlso": "B<-B> によって無視される 25 個の Unicode White_Space コードポイントの正式な一覧は、Unicode 文字データベースの White_Space プロパティです: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ko": {
        "optionB": "25개의 Unicode White_Space 코드 포인트를 무시합니다. B<-b>와 마찬가지로 공백 연속 구간을 단일 공백으로 압축하며, 이 옵션은 B<-b>를 내포합니다. 텍스트 모드(-T, -F, 또는 -Q)가 필요합니다.",
        "seeAlso": "B<-B>가 무시하는 25개 Unicode White_Space 코드 포인트의 공식 목록은 유니코드 문자 데이터베이스(Unicode Character Database)의 White_Space 속성입니다: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "mr": {
        "optionB": "25 युनिकोड White_Space कोड बिंदू दुर्लक्षित करा. B<-b> प्रमाणे रन्स एकेरी स्पेसमध्ये संकुचित करा; हा पर्याय ते गृहीत धरतो. मजकूर मोड आवश्यक आहे (-T, -F, किंवा -Q).",
        "seeAlso": "B<-B> द्वारे दुर्लक्षित केलेल्या 25 युनिकोड White_Space कोड बिंदूंची अधिकृत यादी म्हणजे युनिकोड वर्ण डेटाबेसचा White_Space गुणधर्म: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "nl": {
        "optionB": "Negeer de 25 Unicode White_Space-codepunten. Condenseer witruimtereeksen tot enkele spaties, zoals met B<-b>, wat deze optie impliceert. Vereist tekstmodus (-T, -F of -Q).",
        "seeAlso": "De gezaghebbende lijst van de 25 Unicode White_Space-codepunten die door B<-B> worden genegeerd, is de White_Space-eigenschap van de Unicode Character Database: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "pl": {
        "optionB": "Ignoruje 25 punktów kodowych Unicode White_Space. Zastępuje ciągi pojedynczymi spacjami, jak w przypadku B<-b>, które ta opcja implikuje. Wymaga trybu tekstowego (-T, -F lub -Q).",
        "seeAlso": "Miarodajna lista 25 punktów kodowych Unicode White_Space ignorowanych przez B<-B> to właściwość White_Space bazy danych znaków Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "pt": {
        "optionB": "Ignora os 25 pontos de código Unicode White_Space. Condensa as sequências em espaços simples, como em B<-b>, o que esta opção implica. Requer o modo de texto (-T, -F ou -Q).",
        "seeAlso": "A lista autoritativa dos 25 pontos de código Unicode White_Space ignorados por B<-B> é a propriedade White_Space do Banco de Dados de Caracteres Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ro": {
        "optionB": "Ignoră cele 25 de puncte de cod Unicode White_Space. Condensează secvențele la un singur spațiu, la fel ca B<-b>, pe care această opțiune o implică. Necesită modul text (-T, -F sau -Q).",
        "seeAlso": "Lista autoritară a celor 25 de puncte de cod Unicode White_Space ignorate de B<-B> este proprietatea White_Space din Baza de date de caractere Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ru": {
        "optionB": "Игнорировать 25 кодовых точек Unicode White_Space. Сжимать последовательности пробельных символов в одиночные пробелы, как и B<-b>, который подразумевается этой опцией. Требуется текстовый режим (-T, -F или -Q).",
        "seeAlso": "Авторитетным списком 25 кодовых точек Unicode White_Space, игнорируемых опцией B<-B>, является свойство White_Space из Базы данных символов Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ta": {
        "optionB": "25 யூனிகோட் White_Space குறியீட்டுப் புள்ளிகளைப் புறக்கணிக்கவும். B<-b> போலவே இடைவெளித் தொடர்களை ஒற்றை இடைவெளிகளாகச் சுருக்கவும்; இந்த விருப்பம் அதைக் குறிக்கிறது. உரை முறை தேவை (-T, -F, அல்லது -Q).",
        "seeAlso": "B<-B> புறக்கணிக்கும் 25 யூனிகோட் White_Space குறியீட்டுப் புள்ளிகளின் அதிகாரப்பூர்வ பட்டியல் யூனிகோட் எழுத்துத் தரவுத்தளத்தின் White_Space பண்பாகும்: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "th": {
        "optionB": "ละเว้นโค้ดพอยต์ Unicode White_Space ทั้ง 25 ตัว ยุบช่วงช่องว่างให้เป็นช่องว่างเดียวเช่นเดียวกับ B<-b> ซึ่งตัวเลือกนี้หมายรวมถึงด้วย ต้องใช้โหมดข้อความ (-T, -F หรือ -Q)",
        "seeAlso": "รายการอย่างเป็นทางการของโค้ดพอยต์ Unicode White_Space ทั้ง 25 ตัวที่ B<-B> ละเว้น คือพร็อพเพอร์ตี้ White_Space ในฐานข้อมูลอักขระยูนิโคด: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "tr": {
        "optionB": "25 Unicode White_Space kod noktasını yok say.  Boşluk dizilerini B<-b> seçeneğinde olduğu gibi tek boşluklara sıkıştırır; bu seçenek B<-b>'yi de zımnen kapsar.  Metin modu gerektirir (-T, -F veya -Q).",
        "seeAlso": "B<-B> tarafından yok sayılan 25 Unicode White_Space kod noktasının yetkin listesi, Unicode Karakter Veritabanı'nın White_Space özelliğidir: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "uk": {
        "optionB": "Ігнорує 25 кодових точок Unicode White_Space. Згортає послідовності пробілів до одиничних пробілів, як із B<-b>, що ця опція неявно передбачає. Потребує текстового режиму (-T, -F або -Q).",
        "seeAlso": "Авторитетним списком 25 кодових точок Unicode White_Space, які ігнорує B<-B>, є властивість White_Space Бази даних символів Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "ur": {
        "optionB": "25 یونیکوڈ White_Space کوڈ پوائنٹس کو نظر انداز کریں۔ خالی جگہوں کے تسلسل کو B<-b> کی طرح ایک ایک خالی جگہ میں سمیٹ دیں، جسے یہ آپشن اپنے اندر شامل رکھتا ہے۔ متنی موڈ درکار ہے (-T، -F، یا -Q)۔",
        "seeAlso": "B<-B> کے ذریعے نظر انداز کیے جانے والے 25 یونیکوڈ White_Space کوڈ پوائنٹس کی مستند فہرست یونیکوڈ کریکٹر ڈیٹابیس کی White_Space خصوصیت ہے: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "vi": {
        "optionB": "Bỏ qua 25 điểm mã Unicode White_Space. Thu gọn các chuỗi khoảng trắng thành dấu cách đơn giống như với B<-b>, điều mà tùy chọn này bao hàm. Yêu cầu chế độ văn bản (-T, -F, hoặc -Q).",
        "seeAlso": "Danh sách chính thức của 25 điểm mã Unicode White_Space bị B<-B> bỏ qua là thuộc tính White_Space của Cơ sở dữ liệu ký tự Unicode: E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "zh_CN": {
        "optionB": "忽略 25 个 Unicode White_Space 码点。与 B<-b> 一样，将连续的空白压缩为单个空格，本选项隐含该选项。需要文本模式（-T、-F 或 -Q）。",
        "seeAlso": "被 B<-B> 忽略的 25 个 Unicode White_Space 码点的权威列表，是 Unicode 字符数据库（Unicode Character Database）中的 White_Space 属性：E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
    "zh_TW": {
        "optionB": "忽略這 25 個 Unicode White_Space 碼位。如同 B<-b> 般將連續空白縮減為單一空格，此選項隱含了 B<-b> 的行為。需要文字模式（-T、-F 或 -Q）。",
        "seeAlso": "B<-B> 所忽略之 25 個 Unicode White_Space 碼位的權威清單，即 Unicode 字元資料庫的 White_Space 屬性：E<.UR https://www.unicode.org/Public/UCD/latest/ucd/PropList.txt> E<.UE>",
    },
}


def main() -> None:
    doc = json.load(open(STORE, encoding="utf-8"))
    now = utcnow()
    en = {path_key(r["id"]["path"]): r
          for r in doc["messages"] if r["locale"] == REFERENCE_LOCALE}
    targets = {path_key(OPT_B): "optionB", path_key(SEE_ALSO): "seeAlso"}
    for loc, tr in TRANSLATIONS.items():
        for key, field in targets.items():
            ref = en[key]
            rec = dict(ref, locale=loc, message=tr[field],
                       updated=now, updatedBy="agent")
            doc["messages"] = [
                r for r in doc["messages"]
                if not (r["locale"] == loc and path_key(r["id"]["path"]) == key)
            ] + [rec]
    write_store(doc)
    print(f"filled {len(TRANSLATIONS) * 2} messages across "
          f"{len(TRANSLATIONS)} locales")


if __name__ == "__main__":
    main()
