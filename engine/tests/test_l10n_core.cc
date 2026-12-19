// Standalone unit tests for engine/l10n-core.cc (no crawl dependencies).
// Build: g++ -std=c++11 -I engine engine/l10n-core.cc engine/tests/test_l10n_core.cc
#include "l10n-core.h"

#include <cstdio>
#include <string>

static int failures = 0, checks = 0;

#define EXPECT_EQ(a, b) do {                                              \
    ++checks;                                                             \
    const std::string _a = (a), _b = (b);                                 \
    if (_a != _b) {                                                       \
        ++failures;                                                       \
        std::printf("FAIL %s:%d\n  got:      %s\n  expected: %s\n",       \
                    __FILE__, __LINE__, _a.c_str(), _b.c_str());          \
    }                                                                     \
} while (0)

int main()
{
    using namespace l10n;

    // --- particles -------------------------------------------------------
    EXPECT_EQ(attach_josa("오크", "을"), "오크를");
    EXPECT_EQ(attach_josa("고블린", "를"), "고블린을");
    EXPECT_EQ(attach_josa("쥐", "이"), "쥐가");
    EXPECT_EQ(attach_josa("뱀", "가"), "뱀이");
    EXPECT_EQ(attach_josa("검", "은"), "검은");
    EXPECT_EQ(attach_josa("도끼", "은"), "도끼는");
    EXPECT_EQ(attach_josa("활", "으로"), "활로");          // ㄹ -> 로
    EXPECT_EQ(attach_josa("창", "로"), "창으로");
    EXPECT_EQ(attach_josa("단검", "와"), "단검과");
    EXPECT_EQ(attach_josa("<red>오크</red>", "을"), "<red>오크</red>를");
    EXPECT_EQ(attach_josa("+3 단검", "이"), "+3 단검이");
    EXPECT_EQ(attach_josa("Sigmund", "이"), "Sigmund가");   // d: vowel reading
    EXPECT_EQ(attach_josa("Kiku", "는"), "Kiku는");
    EXPECT_EQ(attach_josa("Xom", "은"), "Xom은");           // m: 엠
    EXPECT_EQ(attach_josa("레벨 7", "로"), "레벨 7로");      // 칠 (ㄹ)
    EXPECT_EQ(attach_josa("레벨 3", "로"), "레벨 3으로");    // 삼
    EXPECT_EQ(attach_josa("물약)", "을"), "물약)을");
    EXPECT_EQ(attach_josa("★", "을"), "★을(를)");
    EXPECT_EQ(resolve_inline_josa("오크{을} 죽였다. 고블린{이} 도망친다."),
              "오크를 죽였다. 고블린이 도망친다.");

    // --- catalog ---------------------------------------------------------
    Catalog c;
    const std::string nouns =
        "%%%%\norc\n\n오크\n"
        "%%%%\ngoblin\n\n고블린\n"
        "%%%%\ndagger\n\n단검\n"
        "%%%%\nquokka\n\n쿼카\n"
        "%%%%\n";
    const std::string msgs =
        "# comment lines are ignored\n"
        "%%%%\nYou die...\n\n당신은 죽었다...\n"
        "%%%%\nYou hit {0}.\n\n{0:을} 공격했다.\n"
        "%%%%\nYou hit {0} but do no damage.\n\n{0:을} 공격했지만 피해를 주지 못했다.\n"
        "%%%%\n{0} hits you.\n\n{0:이} 당신을 공격했다.\n"
        "%%%%\n{0} hits {1}.\n\n{0:이} {1:을} 공격했다.\n"
        "%%%%\n{0} misses {1}.\n\n{0:이} {1:을} 빗나갔다.\n"
        "%%%%\nYou kill {0}!\n\n{0:을} 죽였다!\n"
        "%%%%\n{0} of {1}\n\n{1}의 {0}\n"
        "%%%%\n";
    EXPECT_EQ(std::to_string(c.load(nouns, true)), "4");
    EXPECT_EQ(std::to_string(c.load(msgs)), "8");

    EXPECT_EQ(c.translate("You die..."), "당신은 죽었다...");
    EXPECT_EQ(c.translate("You hit the orc."), "오크를 공격했다.");
    EXPECT_EQ(c.translate("you hit the goblin."), "고블린을 공격했다."); // pre-capitalisation
    // more specific pattern wins over the generic one
    EXPECT_EQ(c.translate("You hit the orc but do no damage."),
              "오크를 공격했지만 피해를 주지 못했다.");
    EXPECT_EQ(c.translate("The goblin hits you."), "고블린이 당신을 공격했다.");
    EXPECT_EQ(c.translate("The orc hits the quokka."), "오크가 쿼카를 공격했다.");
    EXPECT_EQ(c.translate("The orc misses the goblin."), "오크가 고블린을 빗나갔다.");
    // unknown noun: left as-is, particle still chosen
    EXPECT_EQ(c.translate("You kill the gnoll!"), "gnoll을 죽였다!");
    // nested phrase in a capture
    EXPECT_EQ(c.translate("You hit the dagger of orc."), "오크의 단검을 공격했다.");
    // no match: unchanged
    EXPECT_EQ(c.translate("Something completely different."),
              "Something completely different.");
    EXPECT_EQ(c.translate_fragment("an orc"), "오크");

    // --- combat: verb holes, verb-carried particles, '!' intensity -------
    Catalog k;
    k.load("%%%%\norc\n\n오크\n%%%%\ngoblin\n\n고블린\n%%%%\n"
           "orc wizard\n\n오크 마법사\n%%%%\n", Catalog::table::nouns);
    EXPECT_EQ(std::to_string(k.load(
           "%%%%\nhit\n\n{을} 공격했다\n"
           "%%%%\nhits\n\n{을} 공격했다\n"
           "%%%%\nbites\n\n{을} 물었다\n"
           "%%%%\nclumsily bash\n\n{을} 어설프게 후려쳤다\n"
           "%%%%\nreleases spores at\n\n에게 포자를 뿜었다\n%%%%\n",
           Catalog::table::verbs)), "5");
    k.load("%%%%\nYou {0:verb} {1}.\n\n{1}{0}.\n"
           "%%%%\n{0} {1:verb} you.\n\n{0:이} 당신{1}.\n"
           "%%%%\n{0} {1:verb} {2}.\n\n{0:이} {2}{1}.\n"
           "%%%%\nYou dice {0} like an onion.\n\n{0:을} 양파처럼 다졌다.\n%%%%\n");
    EXPECT_EQ(std::to_string(k.verb_count()), "5");
    EXPECT_EQ(resolve_inline_josa(k.translate("You hit the orc.")), "오크를 공격했다.");
    EXPECT_EQ(resolve_inline_josa(k.translate("You hit the goblin!!")), "고블린을 공격했다!!");
    EXPECT_EQ(resolve_inline_josa(k.translate("You clumsily bash the orc!")),
              "오크를 어설프게 후려쳤다!");
    // monster name that is also a noun must not be taken as the verb
    EXPECT_EQ(resolve_inline_josa(k.translate("The orc bites the goblin!!!")),
              "오크가 고블린을 물었다!!!");
    EXPECT_EQ(resolve_inline_josa(k.translate("The orc wizard hits you.")),
              "오크 마법사가 당신을 공격했다.");
    EXPECT_EQ(resolve_inline_josa(k.translate("The goblin releases spores at the orc!")),
              "고블린이 오크에게 포자를 뿜었다!");
    // specific key beats the generic verb pattern
    EXPECT_EQ(resolve_inline_josa(k.translate("You dice the orc like an onion!!")),
              "오크를 양파처럼 다졌다!!");
    // unknown verb: no match, unchanged
    EXPECT_EQ(k.translate("You tickle the orc."), "You tickle the orc.");
    // '!' message that has no '.' form stays unchanged
    EXPECT_EQ(k.translate("Nothing here!"), "Nothing here!");

    // --- possessive fragments ("Lugonu's Hand of Corruption") ------------
    Catalog g;
    g.load("%%%%\nlugonu\n\n루고누\n%%%%\norc\n\n오크\n%%%%\n", Catalog::table::nouns);
    g.load("%%%%\n{0} Hand of Corruption reaches out!\n\n{0} 타락의 손길이 뻗어 나왔다!\n"
           "%%%%\n{0} power protects you.\n\n{0} 권능이 당신을 지켜 준다.\n%%%%\n");
    EXPECT_EQ(g.translate("Lugonu's Hand of Corruption reaches out!"),
              "루고누의 타락의 손길이 뻗어 나왔다!");
    EXPECT_EQ(g.translate("The orc's power protects you."),
              "오크의 권능이 당신을 지켜 준다.");
    // unknown possessive stays as it was
    EXPECT_EQ(g.translate("Bob's power protects you."), "Bob's 권능이 당신을 지켜 준다.");

    // --- ambiguous adjacent holes: "{0} {1} ..." and "...{2}{3}" ---------
    Catalog a;
    a.load("%%%%\nogre\n\n오거\n%%%%\norc\n\n오크\n%%%%\norc wizard\n\n오크 마법사\n"
           "%%%%\nring\n\n반지\n%%%%\n", Catalog::table::nouns);
    a.load("%%%%\n{0} {1} with {2}{3}\n\n{0:이} {2:과} 충돌했다{3}\n"
           "%%%%\n{0} {1} knocked back by the blast.\n\n{0:이} 폭발에 뒤로 밀려났다.\n"
           "%%%%\nYou {0} {1}.\n\n{1:을} 벗었다.\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(a.translate("The ogre collides with the orc.")),
              "오거가 오크와 충돌했다.");
    EXPECT_EQ(resolve_inline_josa(a.translate("The ogre collides with the orc wizard!!")),
              "오거가 오크 마법사와 충돌했다!!");
    EXPECT_EQ(resolve_inline_josa(a.translate("The orc wizard is knocked back by the blast.")),
              "오크 마법사가 폭발에 뒤로 밀려났다.");
    EXPECT_EQ(resolve_inline_josa(a.translate("You remove your ring.")),
              "당신의 반지를 벗었다.");

    // --- Korean speech with English names substituted (database) -------
    Catalog m;
    m.load("%%%%\norc\n\n오크\n%%%%\norc priest\n\n오크 사제\n%%%%\nbeogh\n\n베오그\n%%%%\n",
           Catalog::table::nouns);
    EXPECT_EQ(has_hangul("The orc shouts!") ? "yes" : "no", "no");
    EXPECT_EQ(has_hangul("오크") ? "yes" : "no", "yes");
    EXPECT_EQ(resolve_inline_josa(m.localise_mixed("The orc priest{이} 외친다. \"베오그를 위하여!\"")),
              "오크 사제가 외친다. \"베오그를 위하여!\"");
    EXPECT_EQ(resolve_inline_josa(m.localise_mixed("your orc{은} Beogh{을} 찬양한다.")),
              "당신의 오크는 베오그를 찬양한다.");
    // unknown names stay as they were (josa follows the Latin spelling)
    EXPECT_EQ(resolve_inline_josa(m.localise_mixed("Sigmund{이} 웃는다.")),
              "Sigmund가 웃는다.");
    // @foe@ becomes "you" when the player is the target
    EXPECT_EQ(resolve_inline_josa(m.localise_mixed("The orc{이} you{을} 노려본다.")),
              "오크가 당신을 노려본다.");

    // --- the player as a slot value ("you" / "your") ------------------
    Catalog y;
    y.load("%%%%\norc\n\n오크\n%%%%\n", Catalog::table::nouns);
    y.load("%%%%\n{0} {1} healed.\n\n{0:이} 치유되었다.\n"
           "%%%%\n{0} turn{1} aside {2} attack!\n\n{0:이} {2} 공격을 받아넘겼다!\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(y.translate("You are healed.")), "당신이 치유되었다.");
    EXPECT_EQ(resolve_inline_josa(y.translate("The orc turns aside your attack!")),
              "오크가 당신의 공격을 받아넘겼다!");

    // --- glued suffix holes may be empty for the player ----------------
    Catalog e;
    e.load("%%%%\norc\n\n오크\n%%%%\n", Catalog::table::nouns);
    e.load("%%%%\n{0} riposte{1}.\n\n{0:이} 반격했다.\n"
           "%%%%\nYour {0} meld{1} into your body.\n\n당신의 {0:이} 몸에 녹아들었다.\n"
           "%%%%\n{0} shape{1} a spike launcher from a nearby wall.\n\n"
           "{0:이} 가까운 벽으로 가시 발사대를 빚어냈다.\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(e.translate("You riposte.")), "당신이 반격했다.");
    EXPECT_EQ(resolve_inline_josa(e.translate("The orc ripostes.")), "오크가 반격했다.");
    EXPECT_EQ(resolve_inline_josa(e.translate("You shape a spike launcher from a nearby wall.")),
              "당신이 가까운 벽으로 가시 발사대를 빚어냈다.");
    // a hole that is not a glued suffix still cannot be empty
    EXPECT_EQ(e.translate("Your  meld into your body."), "Your  meld into your body.");

    // --- a trailing hole gives the full stop back to the sentence --------
    Catalog f;
    f.load("%%%%\nscroll\n\n두루마리\n%%%%\n", Catalog::table::nouns);
    f.load("%%%%\nFound {0}\n\n{0:을} 찾았다\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(f.translate("Found a scroll.")), "두루마리를 찾았다.");
    EXPECT_EQ(resolve_inline_josa(f.translate("Found a scroll")), "두루마리를 찾았다");

    // --- several sentences in one message --------------------------------
    Catalog m2;
    m2.load("%%%%\nkobold\n\n코볼트\n%%%%\ndagger\n\n단검\n%%%%\n", Catalog::table::nouns);
    m2.load("%%%%\nYou encounter {0}.\n\n{0:과} 마주쳤다.\n"
            "%%%%\nIt is wielding {0}.\n\n{0:을} 들고 있다.\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(m2.translate("You encounter a kobold. It is wielding a dagger.")),
              "코볼트와 마주쳤다. 단검을 들고 있다.");
    EXPECT_EQ(m2.translate("Nothing here. Nothing there."), "Nothing here. Nothing there.");

    // --- a trailing parenthetical does not decide the particle -----------
    EXPECT_EQ(attach_josa("고대 석조 아치 (빈 곳)", "이"), "고대 석조 아치 (빈 곳)가");
    EXPECT_EQ(attach_josa("문 (열림)", "을"), "문 (열림)을");

    // --- padding around a captured name is kept --------------------------
    Catalog u;
    u.load("%%%%\narmour\n\n방어구\n%%%%\n", Catalog::table::nouns);
    u.load("%%%%\n{0}(go to first with\n\n{0}(첫 항목으로:\n%%%%\n");
    EXPECT_EQ(u.translate("Armour         (go to first with"), "방어구         (첫 항목으로:");

    // --- a lower-case first letter still finds the "You ..." key ---------
    Catalog lc;
    lc.load("%%%%\nslug\n\n민달팽이\n%%%%\n", Catalog::table::nouns);
    lc.load("%%%%\nheadbutt\n\n{을} 들이받았다\n%%%%\n", Catalog::table::verbs);
    lc.load("%%%%\n{0} {1:verb} {2}.\n\n{0:이} {2}{1}.\n"
            "%%%%\nYou {0:verb} {1} but do no damage.\n\n{1}{0}. 하지만 피해를 주지 못했다.\n%%%%\n");
    EXPECT_EQ(resolve_inline_josa(lc.translate("you headbutt the slug but do no damage.")),
              "민달팽이를 들이받았다. 하지만 피해를 주지 못했다.");

    // --- item names --------------------------------------------------------
    Catalog it;
    it.load("%%%%\ndagger\n\n단검\n%%%%\nelectrocution\n\n전격\n%%%%\n"
            "potion\n\n물약\n%%%%\nbubbling\n\n거품이 이는\n%%%%\n"
            "white\n\n하얀\n%%%%\npotion of curing\n\n치료 물약\n%%%%\n"
            "robe\n\n로브\n%%%%\n(worn)\n\n(착용)\n%%%%\n"
            "archmagi\n\n대마법사\n%%%%\ngloves\n\n장갑\n%%%%\n"
            "wand\n\n마법봉\n%%%%\niron\n\n철\n%%%%\n"
            "scroll\n\n두루마리\n%%%%\nwand of digging\n\n굴착 마법봉\n%%%%\n",
            Catalog::table::nouns);
    it.load("%%%%\nYou see here {0}.\n\n여기에 {0:이} 있다.\n%%%%\n");
    EXPECT_EQ(it.translate("You see here a +1 dagger of electrocution."),
              "여기에 +1 전격의 단검이 있다.");
    EXPECT_EQ(it.translate("You see here 3 bubbling white potions."),
              "여기에 거품이 이는 하얀 물약 3개가 있다.");
    EXPECT_EQ(it.translate("You see here 2 potions of curing."),
              "여기에 치료 물약 2개가 있다.");
    EXPECT_EQ(it.translate("You see here a +2 robe of the Archmagi (worn)."),
              "여기에 +2 대마법사의 로브 (착용)가 있다.");
    EXPECT_EQ(it.translate("You see here a pair of gloves."),
              "여기에 장갑이 있다.");
    EXPECT_EQ(it.translate("You see here a scroll labelled XUGLE ZIH."),
              "여기에 'XUGLE ZIH' 두루마리가 있다.");
    EXPECT_EQ(it.translate("You see here a wand of digging (5)."),
              "여기에 굴착 마법봉 (5)이 있다.");
    it.load("%%%%\nstone\n\n돌\n%%%%\nshort sword\n\n숏소드\n%%%%\n"
            "rat\n\n쥐\n%%%%\ncorpse\n\n시체\n%%%%\n", Catalog::table::nouns);
    EXPECT_EQ(it.translate("You see here a +0 short sword; 4 stones."),
              "여기에 +0 숏소드; 돌 4개가 있다.");
    EXPECT_EQ(it.translate("You see here stones."), "여기에 돌이 있다.");
    EXPECT_EQ(it.translate("You see here a rat corpse."),
              "여기에 쥐 시체가 있다.");
    it.load("%%%%\nbat\n\n박쥐\n%%%%\ngoblin\n\n고블린\n%%%%\n"
            "ring\n\n반지\n%%%%\nsee invisible\n\n투명 감지\n%%%%\n",
            Catalog::table::nouns);
    it.load("%%%%\nYou encounter {0}.\n\n{0:와} 마주쳤다.\n%%%%\n");
    EXPECT_EQ(it.translate("You encounter a bat and a rat."),
              "박쥐와 쥐와 마주쳤다.");
    EXPECT_EQ(it.translate("You encounter a bat, a goblin and a rat."),
              "박쥐, 고블린과 쥐와 마주쳤다.");
    EXPECT_EQ(it.translate("You encounter a bat and a frobnitz."),
              "bat and a frobnitz와 마주쳤다.");   // unknown: left as-is
    EXPECT_EQ(it.translate_fragment("a ring of see invisible; ", 0),
              "투명 감지의 반지; ");
    Catalog hud;
    hud.load("%%%%\njackal\n\n자칼\n%%%%\n", Catalog::table::creatures);
    hud.load("%%%%\nwandering\n\n배회 중\n%%%%\nconstriction\n\n조이기\n%%%%\n"
             "ball python\n\n볼파이톤\n%%%%\n", Catalog::table::nouns);
    hud.load("%%%%\n{0:noun} ({1:noun})\n\n{0} ({1})\n%%%%\n");
    EXPECT_EQ(hud.translate("ball python (constriction, wandering)"),
              "볼파이톤 (조이기, 배회 중)");
    EXPECT_EQ(hud.translate("3 jackals (wandering)"), "자칼 3마리 (배회 중)");
    EXPECT_EQ(hud.translate("jackal (fizzbuzz)"), "jackal (fizzbuzz)");
    it.load("%%%%\nstaves\n\n봉술\n%%%%\nstaff\n\n지팡이\n%%%%\n"
            "magical\n\n마법\n%%%%\nunknown\n\n미확인\n%%%%\n",
            Catalog::table::nouns);
    EXPECT_EQ(it.translate("You see here unknown magical staves."),
              "여기에 미확인 마법 지팡이가 있다.");
    it.load("%%%%\nball python\n\n볼파이톤\n%%%%\n", Catalog::table::creatures);
    EXPECT_EQ(it.translate("You see here a ball python corpse."),
              "여기에 볼파이톤 시체가 있다.");
    it.load("%%%%\nAs you open the door, it creaks loudly!\n\n문을 열자 크게 삐걱거렸다!\n%%%%\n"
            "%%%%\nYou {0} {1}.\n\n{1:을} {0}.\n%%%%\n");
    EXPECT_EQ(it.translate("As you open the door, it creaks loudly!"),
              "문을 열자 크게 삐걱거렸다!");
    it.load("%%%%\nlong sword\n\n롱소드\n%%%%\n", Catalog::table::nouns);
    EXPECT_EQ(it.translate("You see here the +2 long sword of Zitusche."),
              "여기에 +2 Zitusche의 롱소드가 있다.");
    EXPECT_EQ(it.translate("You see here the +2 long sword of 영광."),
              "여기에 +2 영광의 롱소드가 있다.");
    EXPECT_EQ(it.translate("You see here the +2 long sword \"Zitusche\"."),
              "여기에 +2 롱소드 \"Zitusche\"가 있다.");
    EXPECT_EQ(it.translate("You see here a long sword of frobs."),
              "여기에 long sword of frobs가 있다.");
    EXPECT_EQ(it.translate("You see here an iron wand."),
              "여기에 철 마법봉이 있다.");

    {
        Catalog bang;
        bang.load("%%%%\n{0} throws {1}.\n\n{0:이} {1:을} 던졌다.\n%%%%\n"
                  "{0} throws {1} at you!\n\n{0:이} {1:을} 당신에게 던졌다!\n%%%%\n");
        EXPECT_EQ(bang.translate("Robin throws a rock at you!"),
                  "Robin이 rock를 당신에게 던졌다!");
        EXPECT_EQ(bang.translate("Robin throws a rock!"),
                  "Robin이 rock를 던졌다!");
    }

    {
        Catalog bk;
        bk.load("%%%%\nSif Muna\n\n시프 무나\n%%%%\n", Catalog::table::nouns);
        EXPECT_EQ(bk.translate_item("the 서 of 불꽃 and 얼음"), "불꽃과 얼음의 서");
        EXPECT_EQ(bk.translate_item("Boris' 연감 of 타오르는 바위"),
                  "Boris의 타오르는 바위의 연감");
        EXPECT_EQ(bk.translate_item("Sif Muna's 논고 on 번개"),
                  "시프 무나의 번개에 관한 논고");
        EXPECT_EQ(bk.translate_item("Qapeq's 냉기 입문 제Four권"),
                  "Qapeq의 냉기 입문 제4권");
        EXPECT_EQ(bk.translate_item("a +0 long sword"), "a +0 long sword");
    }

    {
        Catalog br;
        br.load("%%%%\nmace\n\n메이스\n%%%%\n", Catalog::table::nouns);
        EXPECT_EQ(br.translate_item("the +11 mace of 영광 {speed, rF++ Stlth+}"),
                  "+11 영광의 메이스 {speed, rF++ Stlth+}");
    }

    EXPECT_EQ(attach_josa("부적 \"놀\" {Slay+3 SInv}", "이"),
              "부적 \"놀\" {Slay+3 SInv}이");

    {
        Catalog mu;
        mu.load("%%%%\ntough skin\n\n질긴 피부\n%%%%\nstone body\n\n돌 몸\n%%%%\n",
                Catalog::table::nouns);
        EXPECT_EQ(mu.translate_fragment("tough skin 2, stone body,"),
                  "질긴 피부 2, 돌 몸,");
    }

    // --- {N:noun} holes must translate -----------------------------------
    Catalog nh;
    nh.load("%%%%\ncutter\n\n절단자\n%%%%\n", Catalog::table::nouns);
    nh.load("%%%%\n{0} the {1:noun}\n\n{1} {0}\n%%%%\n");
    EXPECT_EQ(nh.translate("Lee the Cutter"), "절단자 Lee");
    EXPECT_EQ(nh.translate("Press one of the following keys to"),
              "Press one of the following keys to");

    std::printf("%d/%d checks passed\n", checks - failures, checks);
    return failures ? 1 : 0;
}
