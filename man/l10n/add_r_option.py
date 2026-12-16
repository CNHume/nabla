#!/usr/bin/env python3
"""Fill the -R-related messages for every locale (initial translation pass).

Adds translations of the -R option description and the two-line -R example
caption, appends the -G "Also incompatible" sentence, re-keys the renumbered
example commands, and moves the shifted "With -v" paragraph.  Command lines are
copied verbatim; prose is translated, preserving the po4a markup (I<...>, B<...>).
"""

from __future__ import annotations

import json

from common import REFERENCE_LOCALE, STORE, path_key, utcnow, write_store

OPT_R = [{"type": "section", "name": "options"}, {"type": "entry", "name": "R"}]
OPT_G = [{"type": "section", "name": "options"}, {"type": "entry", "name": "G"}]
CAP_TAG = [{"type": "section", "name": "examples"},
           {"type": "entry", "name": "compare-two-scaffolds-with-different-flank-bases-and-gap-length-condensing"},
           {"type": "tag", "name": "text"}]
CAP_ENTRY = [{"type": "section", "name": "examples"},
             {"type": "entry", "name": "compare-two-scaffolds-with-different-flank-bases-and-gap-length-condensing"}]
FASTA_TAG = [{"type": "section", "name": "examples"},
             {"type": "entry", "name": "compare-two-fasta-seq-files"},
             {"type": "tag", "name": "text"}]
FASTA_ENTRY = [{"type": "section", "name": "examples"},
               {"type": "entry", "name": "compare-two-fasta-seq-files"}]

# -R option description, per locale.
OPT_R_T = {
    "am": "በ I<symbols> ውስጥ ያሉ ቁምፊዎች ተከታታይ ክፍሎችን ከማነጻጸሩ በፊት ወደ ነጠላ ቅጂዎች ያዋህዱ፤ ስለዚህ ከአንድ በላይ ርዝመት ያላቸው ተከታታይ ክፍሎች እንደ አንድ ርዝመት ይታያሉ። የተዋሃዱ ተከታታይ ክፍሎች ከራሳቸው ምልክቶች ጋር ይዛመዳሉ፣ ነገር ግን ከሌላ ምልክት ጋር አይዛመዱም። እንደ B<N> (ያልታወቀ ቤዝ) ያሉ የ IUPAC አሻሚነት ኮዶችን ርዝመታቸው ከምልክት ይልቅ ጫጫታ የሆነ የመሰብሰቢያ ክፍተት አድርጎ ለማከም ጠቃሚ ነው። B<-i> ሲሰጥ፣ የተከታታይ ክፍሎቹ ምልክቶች ፊደላቸው ይለወጣሉ፣ እና B<-R N> የ B<n> ተከታታይ ክፍሎችንም ያዋህዳል። ከ B<-G> ጋር አይጣመርም።",
    "ar": "دمج تتابعات الأحرف في I<symbols> إلى نسخ مفردة من كل حرف قبل المقارنة، بحيث تُعامل التتابعات التي يزيد طولها عن واحد على أنها تتابعات طولها واحد. التتابعات المدمجة تطابق رموزها المقابلة، ولا تطابق أي رمز مختلف أبدًا. مفيد لمعاملة رموز الغموض في IUPAC مثل B<N> (قاعدة غير معروفة) كفجوة تجميع يكون طولها ضجيجًا وليس إشارة. عند إعطاء B<-i>، تُطوى حالة أحرف رموز التتابع، وسيدمج B<-R N> تتابعات B<n> أيضًا. غير متوافق مع B<-G>.",
    "bn": "তুলনার আগে I<symbols>-এর অক্ষরের ধারাবাহিক রানগুলিকে প্রতিটি অক্ষরের একক দৃষ্টান্তে ঘনীভূত করে, যাতে একের বেশি দৈর্ঘ্যের রানকে এক দৈর্ঘ্যের রান হিসেবে ধরা হয়। ঘনীভূত রান তাদের নিজ নিজ প্রতীকের সাথে মেলে, কিন্তু ভিন্ন কোনো প্রতীকের সাথে কখনো মেলে না। B<N> (অজানা বেস)-এর মতো IUPAC অ্যাম্বিগুইটি কোডকে এমন একটি সমাবেশ ফাঁক হিসেবে ধরতে কার্যকর যার দৈর্ঘ্য সংকেতের বদলে গোলমাল। B<-i> দেওয়া হলে রানের প্রতীকগুলির কেস ফোল্ড করা হয় এবং B<-R N> B<n>-এর রানও ঘনীভূত করবে। B<-G>-এর সাথে অসামঞ্জস্যপূর্ণ।",
    "cs": "Před porovnáním kondenzuje souvislé úseky znaků v I<symbols> na jednotlivé instance příslušného znaku, takže úseky delší než jeden znak jsou považovány za úseky délky jedna. Kondenzované úseky odpovídají svým příslušným symbolům, ale nikdy jinému symbolu. Užitečné pro zpracování IUPAC kódů nejednoznačnosti, jako je B<N> (neznámá báze), jako mezery v sestavení, jejichž délka je spíše šum než signál. Při zadání B<-i> se u symbolů úseků provede skládání velikosti písmen a B<-R N> kondenzuje také úseky B<n>. Nekompatibilní s B<-G>.",
    "de": "Verdichtet Folgen der Zeichen in I<symbols> vor dem Vergleich zu einzelnen Instanzen des jeweiligen Zeichens, sodass Folgen mit einer Länge größer als eins wie Folgen der Länge eins behandelt werden. Verdichtete Folgen stimmen mit ihren jeweiligen Symbolen überein, aber nie mit einem anderen Symbol. Nützlich, um IUPAC-Mehrdeutigkeitscodes wie B<N> (unbekannte Base) als Assemblierungslücke zu behandeln, deren Länge Rauschen statt Signal ist. Wenn B<-i> angegeben ist, werden die Laufsymbole in der Groß-/Kleinschreibung vereinheitlicht, und B<-R N> verdichtet auch Folgen von B<n>. Nicht kompatibel mit B<-G>.",
    "el": "Συμπυκνώνει ακολουθίες των χαρακτήρων στο I<symbols> σε μεμονωμένες εμφανίσεις του αντίστοιχου χαρακτήρα πριν από τη σύγκριση, ώστε ακολουθίες μήκους μεγαλύτερου του ενός να αντιμετωπίζονται ως ακολουθίες μήκους ένα. Οι συμπυκνωμένες ακολουθίες ταιριάζουν με τα αντίστοιχα σύμβολά τους, αλλά ποτέ με διαφορετικό σύμβολο. Χρήσιμο για την αντιμετώπιση κωδικών ασάφειας IUPAC όπως το B<N> (άγνωστη βάση) ως κενό συναρμολόγησης του οποίου το μήκος είναι θόρυβος και όχι σήμα. Όταν δίνεται το B<-i>, τα σύμβολα των ακολουθιών διπλώνονται ως προς το πεζό/κεφαλαίο, και το B<-R N> θα συμπυκνώσει επίσης ακολουθίες του B<n>. Ασύμβατο με το B<-G>.",
    "en_GB": "Condense runs of the characters in I<symbols> to single instances of their respective character before comparison, so runs of any length greater than one are treated as runs of length one.  Condensed runs match their respective symbols, but never a different symbol.  Useful for treating IUPAC ambiguity codes such as B<N> (unknown base) as an assembly gap whose length is noise rather than signal.  When B<-i> is given, the run symbols are case-folded, and B<-R N> will condense runs of B<n> as well.  Incompatible with B<-G>.",
    "es_ES": "Condensa las secuencias de los caracteres de I<symbols> en instancias únicas de su carácter respectivo antes de la comparación, de modo que las secuencias de longitud mayor que uno se traten como secuencias de longitud uno. Las secuencias condensadas coinciden con sus respectivos símbolos, pero nunca con un símbolo diferente. Útil para tratar los códigos de ambigüedad IUPAC como B<N> (base desconocida) como un hueco de ensamblaje cuya longitud es ruido y no señal. Cuando se da B<-i>, los símbolos de las secuencias se pliegan en mayúsculas/minúsculas, y B<-R N> también condensará las secuencias de B<n>. Incompatible con B<-G>.",
    "fa": "توالی‌های نویسه‌های موجود در I<symbols> را پیش از مقایسه به نمونه‌های تکی از همان نویسه فشرده کنید، به‌طوری که توالی‌های با طول بیش از یک، مانند توالی‌های با طول یک رفتار شوند. توالی‌های فشرده با نمادهای متناظر خود مطابقت دارند، اما هرگز با نمادی متفاوت. برای رفتار با کدهای ابهام IUPAC مانند B<N> (باز ناشناخته) به‌عنوان شکاف سرهم‌بندی که طولش نویز است نه سیگنال، مفید است. وقتی B<-i> داده شود، نمادهای توالی از نظر بزرگی/کوچکی حروف یکسان می‌شوند و B<-R N> توالی‌های B<n> را نیز فشرده خواهد کرد. با B<-G> ناسازگار است.",
    "fr": "Condense les séquences des caractères de I<symbols> en instances uniques de leur caractère respectif avant la comparaison, de sorte que les séquences de longueur supérieure à un soient traitées comme des séquences de longueur un. Les séquences condensées correspondent à leurs symboles respectifs, mais jamais à un symbole différent. Utile pour traiter les codes d'ambiguïté IUPAC tels que B<N> (base inconnue) comme un trou d'assemblage dont la longueur est du bruit plutôt qu'un signal. Lorsque B<-i> est donné, les symboles des séquences sont repliés en casse, et B<-R N> condensera également les séquences de B<n>. Incompatible avec B<-G>.",
    "hi": "I<symbols> में वर्णों के रनों को तुलना से पहले संबंधित वर्ण के एकल उदाहरणों में संघनित करें, ताकि एक से अधिक लंबाई वाले रन एक लंबाई के रन माने जाएं। संघनित रन अपने संबंधित प्रतीकों से मेल खाते हैं, लेकिन कभी भी किसी भिन्न प्रतीक से नहीं। B<N> (अज्ञात बेस) जैसे IUPAC अस्पष्टता कोड को एक असेंबली अंतराल के रूप में मानने के लिए उपयोगी है जिसकी लंबाई संकेत के बजाय शोर है। B<-i> दिए जाने पर, रन प्रतीकों की केस-फोल्डिंग होती है, और B<-R N> B<n> के रनों को भी संघनित करेगा। B<-G> के साथ असंगत।",
    "id": "Padatkan runtunan karakter dalam I<symbols> menjadi satu instans dari karakternya masing-masing sebelum perbandingan, sehingga runtunan yang panjangnya lebih dari satu diperlakukan sebagai runtunan panjang satu. Runtunan yang dipadatkan cocok dengan simbolnya masing-masing, tetapi tidak pernah dengan simbol yang berbeda. Berguna untuk memperlakukan kode ambiguitas IUPAC seperti B<N> (basa tak dikenal) sebagai celah perakitan yang panjangnya adalah derau, bukan sinyal. Jika B<-i> diberikan, simbol runtunan dilipat huruf besar/kecilnya, dan B<-R N> juga akan memadatkan runtunan B<n>. Tidak kompatibel dengan B<-G>.",
    "it": "Condensa le sequenze dei caratteri in I<symbols> in singole istanze del rispettivo carattere prima del confronto, così che sequenze di lunghezza maggiore di uno siano trattate come sequenze di lunghezza uno. Le sequenze condensate corrispondono ai rispettivi simboli, ma mai a un simbolo diverso. Utile per trattare i codici di ambiguità IUPAC come B<N> (base sconosciuta) come un vuoto di assemblaggio la cui lunghezza è rumore e non segnale. Quando viene dato B<-i>, i simboli delle sequenze vengono normalizzati per maiuscole/minuscole e B<-R N> condenserà anche le sequenze di B<n>. Incompatibile con B<-G>.",
    "ja": "比較の前に、I<symbols> 内の文字の連なりを各文字の単一のインスタンスに圧縮し、長さが 1 を超える連なりは長さ 1 の連なりとして扱います。圧縮された連なりはそれぞれの記号とだけ一致し、異なる記号とは決して一致しません。B<N>(不明な塩基)のような IUPAC あいまいコードを、その長さがシグナルではなくノイズであるアセンブリギャップとして扱うのに役立ちます。B<-i> が指定された場合、連なりの記号は大文字小文字が折り畳まれ、B<-R N> は B<n> の連なりも圧縮します。B<-G> とは互換性がありません。",
    "ko": "비교 전에 I<symbols>에 있는 문자의 연속 구간을 각 문자의 단일 인스턴스로 압축하여, 길이가 1보다 큰 구간을 길이 1의 구간으로 취급한다. 압축된 구간은 각자의 기호와 일치하지만 다른 기호와는 결코 일치하지 않는다. B<N>(미지의 염기)과 같은 IUPAC 모호성 코드를 길이가 신호가 아니라 잡음인 조립 간격으로 취급하는 데 유용하다. B<-i>가 주어지면 구간 기호의 대소문자가 접히고, B<-R N>은 B<n>의 구간도 압축한다. B<-G>와 호환되지 않는다.",
    "mr": "तुलना करण्यापूर्वी I<symbols> मधील वर्णांचे रन त्यांच्या संबंधित वर्णाच्या एकेरी उदाहरणांमध्ये संकुचित करा, जेणेकरून एकापेक्षा जास्त लांबीचे रन एक लांबीचे रन मानले जातील. संकुचित रन त्यांच्या संबंधित चिन्हांशी जुळतात, परंतु वेगळ्या चिन्हाशी कधीही जुळत नाहीत. B<N> (अज्ञात बेस) सारखे IUPAC संदिग्धता कोड, ज्याची लांबी सिग्नलऐवजी गोंगाट असते, अशा असेंब्ली अंतराच्या रूपात हाताळण्यासाठी उपयुक्त. B<-i> दिल्यास रन चिन्हांचे केस-फोल्डिंग होते आणि B<-R N> B<n> चे रनही संकुचित करेल. B<-G> शी विसंगत.",
    "nl": "Condenseer reeksen van de tekens in I<symbols> vóór de vergelijking tot afzonderlijke instanties van het betreffende teken, zodat reeksen met een lengte groter dan één als reeksen van lengte één worden behandeld. Gecondenseerde reeksen komen overeen met hun eigen symbolen, maar nooit met een ander symbool. Handig om IUPAC-ambiguïteitscodes zoals B<N> (onbekende base) te behandelen als een assemblagegat waarvan de lengte ruis is in plaats van signaal. Wanneer B<-i> wordt gegeven, worden de reekssymbolen in hoofdlettergebruik genormaliseerd en zal B<-R N> ook reeksen van B<n> condenseren. Niet compatibel met B<-G>.",
    "pl": "Kondensuje ciągi znaków w I<symbols> do pojedynczych wystąpień danego znaku przed porównaniem, tak aby ciągi dłuższe niż jeden znak były traktowane jak ciągi o długości jeden. Skondensowane ciągi pasują do swoich symboli, ale nigdy do innego symbolu. Przydatne do traktowania kodów niejednoznaczności IUPAC, takich jak B<N> (nieznana zasada), jako luki w złożeniu, której długość jest szumem, a nie sygnałem. Gdy podano B<-i>, symbole ciągów są składane według wielkości liter, a B<-R N> skondensuje także ciągi B<n>. Niekompatybilne z B<-G>.",
    "pt": "Condensa sequências dos caracteres em I<symbols> em instâncias únicas do respectivo caractere antes da comparação, de modo que sequências de comprimento maior que um sejam tratadas como sequências de comprimento um. Sequências condensadas correspondem aos seus respectivos símbolos, mas nunca a um símbolo diferente. Útil para tratar códigos de ambiguidade IUPAC como B<N> (base desconhecida) como uma lacuna de montagem cujo comprimento é ruído em vez de sinal. Quando B<-i> é fornecido, os símbolos das sequências são normalizados quanto a maiúsculas/minúsculas, e B<-R N> também condensará sequências de B<n>. Incompatível com B<-G>.",
    "ro": "Condensează secvențele caracterelor din I<symbols> în instanțe unice ale caracterului respectiv înainte de comparare, astfel încât secvențele cu lungime mai mare de unu să fie tratate ca secvențe de lungime unu. Secvențele condensate se potrivesc cu simbolurile lor respective, dar niciodată cu un simbol diferit. Util pentru a trata codurile de ambiguitate IUPAC, cum ar fi B<N> (bază necunoscută), ca un gol de asamblare a cărui lungime este zgomot, nu semnal. Când se dă B<-i>, simbolurile secvențelor sunt normalizate ca majuscule/minuscule, iar B<-R N> va condensa și secvențele de B<n>. Incompatibil cu B<-G>.",
    "ru": "Сжимает последовательности символов из I<symbols> до одиночных экземпляров соответствующего символа перед сравнением, так что последовательности длиной больше одного обрабатываются как последовательности длины один. Сжатые последовательности совпадают со своими символами, но никогда с другим символом. Полезно для обработки кодов неоднозначности IUPAC, таких как B<N> (неизвестное основание), как сборочного пропуска, длина которого является шумом, а не сигналом. Если задан B<-i>, регистр символов последовательностей приводится к единому виду, и B<-R N> также сожмёт последовательности B<n>. Несовместимо с B<-G>.",
    "ta": "ஒப்பீட்டிற்கு முன் I<symbols> இல் உள்ள எழுத்துகளின் தொடர்களை அந்தந்த எழுத்தின் ஒற்றை நிகழ்வுகளாகச் சுருக்கவும்; இதனால் ஒன்றுக்கு மேற்பட்ட நீளமுள்ள தொடர்கள் ஒரு நீளமுள்ள தொடர்களாகக் கருதப்படும். சுருக்கப்பட்ட தொடர்கள் அவற்றின் சொந்த குறியீடுகளுடன் பொருந்தும், ஆனால் வேறு குறியீட்டுடன் ஒருபோதும் பொருந்தாது. B<N> (தெரியாத அடிப்படை) போன்ற IUPAC தெளிவின்மைக் குறியீடுகளை, நீளம் சமிக்ஞையை விட இரைச்சலாக இருக்கும் ஒரு தொகுப்பு இடைவெளியாகக் கருத பயனுள்ளது. B<-i> கொடுக்கப்படும்போது, தொடர் குறியீடுகளின் எழுத்துவடிவம் மடிக்கப்படும், மேலும் B<-R N> B<n> தொடர்களையும் சுருக்கும். B<-G> உடன் பொருந்தாது.",
    "th": "ยุบช่วงอักขระที่ซ้ำกันใน I<symbols> ให้เป็นอินสแตนซ์เดี่ยวของอักขระนั้นก่อนการเปรียบเทียบ เพื่อให้ช่วงที่มีความยาวเกินหนึ่งถูกปฏิบัติเหมือนช่วงความยาวหนึ่ง ช่วงที่ถูกยุบจะตรงกับสัญลักษณ์ของตัวเองเท่านั้น และไม่ตรงกับสัญลักษณ์อื่น การใช้กับรหัสความกำกวมของ IUPAC เช่น B<N> (เบสที่ไม่ทราบค่า) ในฐานะช่องว่างการประกอบที่มีความยาวเป็นสัญญาณรบกวนมากกว่าสัญญาณ เมื่อระบุ B<-i> สัญลักษณ์ของช่วงจะถูกพับตัวพิมพ์เล็กใหญ่ และ B<-R N> จะยุบช่วงของ B<n> ด้วย เข้ากันไม่ได้กับ B<-G>",
    "tr": "I<symbols> içindeki karakterlerin ardışık dizilerini karşılaştırmadan önce ilgili karakterin tek örneklerine sıkıştırır; böylece uzunluğu birden büyük olan diziler bir uzunlukta diziler olarak ele alınır. Sıkıştırılmış diziler kendi simgeleriyle eşleşir, ancak asla farklı bir simgeyle eşleşmez. B<N> (bilinmeyen baz) gibi IUPAC belirsizlik kodlarını, uzunluğu sinyalden çok gürültü olan bir birleştirme boşluğu olarak ele almak için kullanışlıdır. B<-i> verildiğinde dizi simgeleri büyük/küçük harf katlamasına tabi tutulur ve B<-R N>, B<n> dizilerini de sıkıştırır. B<-G> ile uyumlu değildir.",
    "uk": "Згортає послідовності символів у I<symbols> до одиничних екземплярів відповідного символу перед порівнянням, тож послідовності довжиною понад один обробляються як послідовності довжини один. Згорнуті послідовності збігаються зі своїми символами, але ніколи з іншим символом. Корисно для обробки кодів неоднозначності IUPAC, таких як B<N> (невідома основа), як складального пропуску, довжина якого є шумом, а не сигналом. Якщо задано B<-i>, регістр символів послідовностей зводиться до єдиного вигляду, і B<-R N> також згорне послідовності B<n>. Несумісно з B<-G>.",
    "ur": "I<symbols> میں حروف کے تسلسل کو موازنے سے پہلے متعلقہ حرف کی ایک ایک مثال میں سمیٹ دیں، تاکہ ایک سے زیادہ لمبائی والے تسلسل کو ایک لمبائی والا تسلسل سمجھا جائے۔ سمٹے ہوئے تسلسل اپنے اپنے نشانات سے ملتے ہیں، مگر کسی مختلف نشان سے کبھی نہیں۔ B<N> (نامعلوم بیس) جیسے IUPAC ابہامی کوڈز کو ایک اسمبلی خلا کے طور پر برتنے کے لیے مفید ہے جس کی لمبائی سگنل کے بجائے شور ہے۔ B<-i> دیے جانے پر تسلسل کے نشانات کے حروفِ صغیر/کبیر یکساں کیے جاتے ہیں، اور B<-R N> B<n> کے تسلسل بھی سمیٹ دے گا۔ B<-G> کے ساتھ غیر مطابقت رکھتا ہے۔",
    "vi": "Thu gọn các chuỗi ký tự trong I<symbols> thành các thể hiện đơn lẻ của ký tự tương ứng trước khi so sánh, sao cho các chuỗi có độ dài lớn hơn một được coi như chuỗi độ dài một. Các chuỗi đã thu gọn khớp với ký hiệu tương ứng của chúng, nhưng không bao giờ khớp với một ký hiệu khác. Hữu ích để coi các mã mơ hồ IUPAC như B<N> (base chưa biết) là một khoảng trống lắp ráp mà độ dài của nó là nhiễu chứ không phải tín hiệu. Khi có B<-i>, các ký hiệu chuỗi được gập kiểu chữ hoa/thường, và B<-R N> cũng sẽ thu gọn các chuỗi B<n>. Không tương thích với B<-G>.",
    "zh_CN": "在比较之前，将 I<symbols> 中字符的连续串压缩为相应字符的单个实例，从而使长度大于一的串被视为长度为一的串。压缩后的串与其各自的符号匹配，但绝不与不同符号匹配。可用于将 B<N>（未知碱基）等 IUPAC 歧义码视为长度是噪声而非信号的组装缺口。若给出 B<-i>，串符号会进行大小写折叠，且 B<-R N> 也会压缩 B<n> 的串。与 B<-G> 不兼容。",
    "zh_TW": "在比較之前，將 I<symbols> 中字元的連續串壓縮為相應字元的單一實例，使長度大於一的串視為長度為一的串。壓縮後的串與其各自符號相符，但絕不會與不同符號相符。可用於將 B<N>（未知鹼基）等 IUPAC 歧義碼視為長度是雜訊而非訊號的組裝缺口。若給出 B<-i>，串符號會進行大小寫折疊，且 B<-R N> 也會壓縮 B<n> 的串。與 B<-G> 不相容。",
}

# Two-line example caption, per locale (tag:text line, then entry line).
CAP_T = {
    "am": ("የተለያዩ የጎን ቤዞች እና የክፍተት ርዝመት ያላቸውን ሁለት ስካፎልዶች አወዳድር፣ እያንዳንዱን የ N ተከታታይ ክፍል በማዋሃድ", "ክፍተቱ አንድ ጊዜ እንዲቆጠር:"),
    "ar": ("قارن بين سقالتين مختلفتين في قواعد الأطراف وطول الفجوة، مع دمج", "كل تتابع N بحيث تُحسب الفجوة مرة واحدة:"),
    "bn": ("ভিন্ন পার্শ্ব বেস ও ফাঁক দৈর্ঘ্যের দুটি স্ক্যাফোল্ড তুলনা করুন, প্রতিটি", "N রান ঘনীভূত করে যাতে ফাঁকটি একবার গণনা করা হয়:"),
    "cs": ("Porovnejte dva skafoldy s různými bázemi na okrajích a délkou mezery,", "přičemž každý úsek N kondenzujte, aby se mezera započítala jednou:"),
    "de": ("Vergleiche zwei Scaffolds mit unterschiedlichen Flankenbasen und Lückenlängen,", "wobei jede N-Folge verdichtet wird, sodass die Lücke einmal zählt:"),
    "el": ("Συγκρίνετε δύο scaffolds με διαφορετικές πλευρικές βάσεις και μήκος κενού,", "συμπυκνώνοντας κάθε ακολουθία N ώστε το κενό να μετρά μία φορά:"),
    "en_GB": ("Compare two scaffolds with different flank bases and gap length, condensing", "each N run so the gap counts once:"),
    "es_ES": ("Compara dos andamios con bases laterales y longitud de hueco diferentes,", "condensando cada secuencia de N para que el hueco cuente una vez:"),
    "fa": ("دو داربست با بازهای جانبی و طول شکاف متفاوت را مقایسه کنید،", "با فشرده‌سازی هر توالی N تا شکاف یک بار شمرده شود:"),
    "fr": ("Comparez deux échafaudages aux bases flanquantes et longueurs de trou différentes,", "en condensant chaque séquence de N pour que le trou compte une fois :"),
    "hi": ("भिन्न पार्श्व क्षार और अंतराल लंबाई वाले दो स्कैफोल्ड की तुलना करें, प्रत्येक", "N रन को संघनित करके ताकि अंतराल एक बार गिना जाए:"),
    "id": ("Bandingkan dua scaffold dengan basa sisi dan panjang celah yang berbeda,", "dengan memadatkan setiap runtunan N agar celah dihitung sekali:"),
    "it": ("Confronta due scaffold con basi fiancheggianti e lunghezza del vuoto diverse,", "condensando ogni sequenza di N affinché il vuoto conti una sola volta:"),
    "ja": ("側方塩基とギャップ長の異なる 2 つのスキャフォールドを比較します。", "各 N の連なりを圧縮し、ギャップを 1 回だけ数えます:"),
    "ko": ("측면 염기와 간격 길이가 다른 두 스캐폴드를 비교하되,", "각 N 구간을 압축하여 간격이 한 번만 세어지게 한다:"),
    "mr": ("भिन्न पार्श्व बेस व अंतर लांबी असलेल्या दोन स्कॅफोल्डची तुलना करा, प्रत्येक", "N रन संकुचित करून जेणेकरून अंतर एकदाच मोजले जाईल:"),
    "nl": ("Vergelijk twee scaffolds met verschillende flankerende basen en gap-lengte,", "waarbij elke N-reeks wordt gecondenseerd zodat de gap één keer telt:"),
    "pl": ("Porównaj dwa rusztowania o różnych zasadach bocznych i długości przerwy,", "kondensując każdy ciąg N, aby przerwa liczyła się raz:"),
    "pt": ("Compare dois scaffolds com bases de flanco e comprimentos de lacuna diferentes,", "condensando cada sequência de N para que a lacuna conte uma vez:"),
    "ro": ("Compară două schele cu baze de flanc și lungimi de gol diferite,", "condensând fiecare secvență de N pentru ca golul să conteze o singură dată:"),
    "ru": ("Сравните два скаффолда с разными фланкирующими основаниями и длиной пропуска,", "сжимая каждую последовательность N так, чтобы пропуск считался один раз:"),
    "ta": ("வெவ்வேறு பக்க அடிப்படைகளும் இடைவெளி நீளமும் கொண்ட இரு சாரக்கட்டுகளை ஒப்பிடவும்,", "ஒவ்வொரு N தொடரையும் சுருக்கி இடைவெளி ஒருமுறை கணக்கிடப்படும்:"),
    "th": ("เปรียบเทียบสแคฟโฟลด์สองอันที่มีเบสด้านข้างและความยาวช่องว่างต่างกัน", "โดยยุบช่วง N แต่ละช่วงเพื่อให้ช่องว่างนับครั้งเดียว:"),
    "tr": ("Farklı yan bazlara ve boşluk uzunluklarına sahip iki iskeleyi karşılaştırın;", "her N dizisini sıkıştırarak boşluğun bir kez sayılmasını sağlayın:"),
    "uk": ("Порівняйте два скаффолди з різними фланкуючими основами та довжиною пропуску,", "згортаючи кожну послідовність N так, щоб пропуск рахувався один раз:"),
    "ur": ("مختلف پہلو بیس اور خلا کی لمبائی والے دو اسکافولڈ کا موازنہ کریں،", "ہر N تسلسل کو سمیٹ کر تاکہ خلا ایک بار شمار ہو:"),
    "vi": ("So sánh hai khung với base bên sườn và độ dài khoảng trống khác nhau,", "thu gọn từng chuỗi N để khoảng trống được đếm một lần:"),
    "zh_CN": ("比较侧翼碱基和缺口长度不同的两个支架，压缩每个", "N 串，使缺口只计一次："),
    "zh_TW": ("比較側翼鹼基與缺口長度不同的兩個支架，壓縮每個", "N 串，使缺口只計一次："),
}

# The -G "Also incompatible" sentence, per locale (appended after the existing text).
G_ALSO = {
    "am": "  እንዲሁም ከ B<-b>፣ B<-B>፣ ወይም B<-R> ጋር አይጣመርም፤ እነዚህ የግቤት ምልክቶችን በማዋሃድ ርዝመታቸውን ይለውጣሉ።",
    "ar": "  كما أنه غير متوافق مع B<-b> أو B<-B> أو B<-R>، التي تدمج رموز الإدخال وتغيّر امتداداتها.",
    "bn": "  এছাড়াও B<-b>, B<-B>, বা B<-R>-এর সাথে অসামঞ্জস্যপূর্ণ, যেগুলি ইনপুট প্রতীক ঘনীভূত করে এবং তাদের বিস্তার বদলায়।",
    "cs": "  Rovněž nekompatibilní s B<-b>, B<-B> nebo B<-R>, které kondenzují vstupní symboly a mění jejich rozsahy.",
    "de": "  Ebenfalls nicht kompatibel mit B<-b>, B<-B> oder B<-R>, die Eingabesymbole verdichten und ihre Spannen verändern.",
    "el": "  Επίσης ασύμβατο με B<-b>, B<-B> ή B<-R>, που συμπυκνώνουν σύμβολα εισόδου και μεταβάλλουν τις εκτάσεις τους.",
    "en_GB": "  Also incompatible with B<-b>, B<-B>, or B<-R>, which condense input symbols, altering their spans.",
    "es_ES": "  También incompatible con B<-b>, B<-B> o B<-R>, que condensan los símbolos de entrada y alteran sus extensiones.",
    "fa": "  همچنین با B<-b>، B<-B> یا B<-R> ناسازگار است که نمادهای ورودی را فشرده و بازه‌های آنها را تغییر می‌دهند.",
    "fr": "  Également incompatible avec B<-b>, B<-B> ou B<-R>, qui condensent les symboles d'entrée et modifient leurs étendues.",
    "hi": "  B<-b>, B<-B>, या B<-R> के साथ भी असंगत, जो इनपुट प्रतीकों को संघनित करते हैं और उनके विस्तार बदल देते हैं।",
    "id": "  Juga tidak kompatibel dengan B<-b>, B<-B>, atau B<-R>, yang memadatkan simbol masukan dan mengubah rentangnya.",
    "it": "  Incompatibile anche con B<-b>, B<-B> o B<-R>, che condensano i simboli in ingresso alterandone le estensioni.",
    "ja": "  また、入力シンボルを圧縮してその範囲を変える B<-b>、B<-B>、または B<-R> とも互換性がありません。",
    "ko": "  입력 기호를 압축하여 그 범위를 바꾸는 B<-b>, B<-B>, 또는 B<-R>과도 호환되지 않는다.",
    "mr": "  B<-b>, B<-B>, किंवा B<-R> शी देखील विसंगत, जे इनपुट चिन्हे संकुचित करून त्यांचे विस्तार बदलतात.",
    "nl": "  Ook niet compatibel met B<-b>, B<-B> of B<-R>, die invoersymbolen condenseren en hun bereik veranderen.",
    "pl": "  Również niekompatybilne z B<-b>, B<-B> lub B<-R>, które kondensują symbole wejściowe i zmieniają ich zakresy.",
    "pt": "  Também incompatível com B<-b>, B<-B> ou B<-R>, que condensam os símbolos de entrada, alterando suas extensões.",
    "ro": "  De asemenea incompatibil cu B<-b>, B<-B> sau B<-R>, care condensează simbolurile de intrare, modificându-le întinderea.",
    "ru": "  Также несовместимо с B<-b>, B<-B> или B<-R>, которые сжимают входные символы, изменяя их диапазоны.",
    "ta": "  B<-b>, B<-B>, அல்லது B<-R> ஆகியவற்றுடனும் பொருந்தாது; அவை உள்ளீட்டுக் குறியீடுகளைச் சுருக்கி அவற்றின் வீச்சுகளை மாற்றுகின்றன.",
    "th": "  ยังเข้ากันไม่ได้กับ B<-b>, B<-B> หรือ B<-R> ซึ่งยุบสัญลักษณ์อินพุตและเปลี่ยนช่วงของมัน",
    "tr": "  Ayrıca girdi sembollerini sıkıştırıp kapsamlarını değiştiren B<-b>, B<-B> veya B<-R> ile uyumlu değildir.",
    "uk": "  Також несумісно з B<-b>, B<-B> або B<-R>, які згортають вхідні символи, змінюючи їхні діапазони.",
    "ur": "  نیز B<-b>، B<-B>، یا B<-R> کے ساتھ غیر مطابقت رکھتا ہے، جو ان پٹ نشانات سمیٹ کر ان کے پھیلاؤ بدل دیتے ہیں۔",
    "vi": "  Cũng không tương thích với B<-b>, B<-B> hoặc B<-R>, những tùy chọn thu gọn ký hiệu đầu vào và làm thay đổi phạm vi của chúng.",
    "zh_CN": "  还与 B<-b>、B<-B> 或 B<-R> 不兼容，这些选项会压缩输入符号并改变其跨度。",
    "zh_TW": "  也與 B<-b>、B<-B> 或 B<-R> 不相容，這些選項會壓縮輸入符號並改變其範圍。",
}


def main() -> None:
    doc = json.load(open(STORE, encoding="utf-8"))
    now = utcnow()
    en = {path_key(r["id"]["path"]): r
          for r in doc["messages"] if r["locale"] == REFERENCE_LOCALE}
    locales = sorted({r["locale"] for r in doc["messages"]
                      if r["locale"] != REFERENCE_LOCALE})

    def upsert(locale: str, path: list[dict], message: str) -> None:
        key = path_key(path)
        rec = dict(en[key], locale=locale, message=message,
                   updated=now, updatedBy="agent")
        doc["messages"] = [
            r for r in doc["messages"]
            if not (r["locale"] == locale and path_key(r["id"]["path"]) == key)
        ] + [rec]

    def copy_ref(locale: str, path: list[dict]) -> None:
        upsert(locale, path, en[path_key(path)]["message"])

    for loc in locales:
        # 1. -R option description (missing).
        upsert(loc, OPT_R, OPT_R_T[loc])
        # 2. Two-line example caption (missing).
        upsert(loc, CAP_TAG, CAP_T[loc][0])
        upsert(loc, CAP_ENTRY, CAP_T[loc][1])
        # 3. -G: append the "Also incompatible" sentence.
        if loc in G_ALSO:
            g = en[path_key(OPT_G)]
            cur = next((r["message"] for r in doc["messages"]
                        if r["locale"] == loc and path_key(r["id"]["path"]) == path_key(OPT_G)), None)
            if cur is not None and G_ALSO[loc] not in cur:
                upsert(loc, OPT_G, cur + G_ALSO[loc])
        # 4. The "With -v" prose shifted from paragraph:3 to paragraph:4.
        #    Capture its existing translation before the command paragraphs
        #    below overwrite paragraph:3.
        p3 = [{"type": "section", "name": "examples"},
              {"type": "paragraph", "name": "3"}]
        p4 = [{"type": "section", "name": "examples"},
              {"type": "paragraph", "name": "4"}]
        old_p3 = next((r for r in doc["messages"]
                       if r["locale"] == loc and path_key(r["id"]["path"]) == path_key(p3)), None)
        upsert(loc, p4, old_p3["message"] if old_p3 else en[path_key(p4)]["message"])
        # 5. Renumbered command paragraphs: copy the reference verbatim.
        for n in ("1", "2", "3"):
            copy_ref(loc, [{"type": "section", "name": "examples"},
                           {"type": "paragraph", "name": n}])
        # 6. Re-stamp the false-stale FASTA example (text is unchanged).
        for p in (FASTA_TAG, FASTA_ENTRY):
            cur = next((r for r in doc["messages"]
                        if r["locale"] == loc and path_key(r["id"]["path"]) == path_key(p)), None)
            if cur is not None:
                upsert(loc, p, cur["message"])

    write_store(doc)
    print(f"filled -R messages across {len(locales)} locales")


if __name__ == "__main__":
    main()
