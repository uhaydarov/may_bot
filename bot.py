import telebot
import anthropic
from google import genai
from google.genai import types
from gtts import gTTS
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
import os
import io
import json
import tempfile
import requests
import subprocess
import sys
import threading
import time
from dotenv import load_dotenv

load_dotenv()

# === TOKENLAR ===
TELEGRAM_TOKEN = os.getenv("TELEGRAM_TOKEN")
ANTHROPIC_API_KEY = os.getenv("ANTHROPIC_API_KEY")
GEMINI_API_KEY = os.getenv("GEMINI_API_KEY")

bot = telebot.TeleBot(TELEGRAM_TOKEN)
claude = anthropic.Anthropic(api_key=ANTHROPIC_API_KEY)
client = genai.Client(api_key=GEMINI_API_KEY)

# === CLAUDE MODELLARI ===
current_model = {"name": "claude-haiku-3-5-20241022", "label": "⚡ Haiku"}

CLAUDE_MODELS = {
    "haiku":  {"name": "claude-haiku-3-5-20241022",  "label": "⚡ Haiku (Tez & Arzon)"},
    "sonnet": {"name": "claude-sonnet-4-5-20250514",  "label": "🔥 Sonnet (O'rtacha)"},
    "opus":   {"name": "claude-opus-4-5-20251101",    "label": "💎 Opus (Eng kuchli)"}
}

# === GEMINI MODELLARI ===
GEMINI_MODELS = {
    "flash":    {"name": "gemini-2.0-flash",      "label": "⚡ Gemini Flash (Tez & Bepul)"},
    "pro":      {"name": "gemini-2.0-flash-exp",  "label": "🔥 Gemini Flash Exp"},
    "gemini15": {"name": "gemini-1.5-pro",        "label": "💎 Gemini 1.5 Pro"}
}

# === FOYDALANUVCHI SOZLAMALARI ===
user_settings = {}

def get_user_settings(user_id):
    if user_id not in user_settings:
        user_settings[user_id] = {
            "voice_mode": False,
            "language": "uz",
            "ai_engine": "claude",
            "gemini_model": "flash"
        }
    return user_settings[user_id]

# ============================================================
# 🔄 AUTO UPDATE — Internet orqali o'zini yangilash
# ============================================================
GITHUB_RAW_URL = "https://raw.githubusercontent.com/YOUR_USERNAME/YOUR_REPO/main/bot.py"
# ^^^ BU YERGA O'Z GITHUB RAW URL INGIZNI QOYING ^^^

BOT_FILE = os.path.abspath(__file__)
UPDATE_INTERVAL = 3600  # Har 1 soatda tekshiradi (sekundlarda)

def get_remote_version():
    """GitHub dan so'nggi bot.py versiyasini olish"""
    try:
        resp = requests.get(GITHUB_RAW_URL, timeout=10)
        if resp.status_code == 200:
            return resp.text
        return None
    except Exception as e:
        print(f"[Update] Versiya tekshirishda xatolik: {e}")
        return None

def get_local_version():
    """Mahalliy bot.py ni o'qish"""
    try:
        with open(BOT_FILE, "r", encoding="utf-8") as f:
            return f.read()
    except Exception as e:
        print(f"[Update] Mahalliy fayl o'qishda xatolik: {e}")
        return None

def apply_update(new_code):
    """Yangi kodni yozib, botni qayta ishga tushirish"""
    try:
        # Backup saqlash
        backup_file = BOT_FILE + ".backup"
        with open(backup_file, "w", encoding="utf-8") as f:
            f.write(get_local_version())
        
        # Yangi kodni yozish
        with open(BOT_FILE, "w", encoding="utf-8") as f:
            f.write(new_code)
        
        print("[Update] ✅ Yangi kod yozildi. Bot qayta ishga tushmoqda...")
        
        # Botni qayta ishga tushirish
        os.execv(sys.executable, [sys.executable] + sys.argv)
        
    except Exception as e:
        print(f"[Update] ❌ Yangilashda xatolik: {e}")
        # Xatolik bo'lsa backup ga qaytish
        try:
            backup_file = BOT_FILE + ".backup"
            if os.path.exists(backup_file):
                with open(backup_file, "r", encoding="utf-8") as f:
                    backup_code = f.read()
                with open(BOT_FILE, "w", encoding="utf-8") as f:
                    f.write(backup_code)
                print("[Update] 🔄 Backup ga qaytildi!")
        except:
            pass

def check_and_update():
    """Yangilanishni tekshirish va qo'llash"""
    print("[Update] 🔍 Yangilanish tekshirilmoqda...")
    
    remote = get_remote_version()
    local = get_local_version()
    
    if remote is None:
        print("[Update] ⚠️ GitHub ga ulanib bo'lmadi")
        return False
    
    if remote.strip() != local.strip():
        print("[Update] 🆕 Yangi versiya topildi! Yangilanmoqda...")
        apply_update(remote)
        return True
    else:
        print("[Update] ✅ Bot allaqachon so'nggi versiyada")
        return False

def auto_update_loop():
    """Fon jarayonida avtomatik yangilanish"""
    # Birinchi tekshirishni 30 soniyadan keyin boshlash
    time.sleep(30)
    
    while True:
        try:
            check_and_update()
        except Exception as e:
            print(f"[Update] Loop xatoligi: {e}")
        
        # Keyingi tekshirishgacha kutish
        time.sleep(UPDATE_INTERVAL)

def start_auto_update():
    """Auto-update thread ni boshlash"""
    if GITHUB_RAW_URL and "YOUR_USERNAME" not in GITHUB_RAW_URL:
        update_thread = threading.Thread(target=auto_update_loop, daemon=True)
        update_thread.start()
        print(f"[Update] 🚀 Auto-update yoqildi! Har {UPDATE_INTERVAL//60} daqiqada tekshiriladi")
    else:
        print("[Update] ⚠️ GITHUB_RAW_URL sozlanmagan. Auto-update o'chirilgan.")

# ============================================================
# START
# ============================================================
@bot.message_handler(commands=['start'])
def start(message):
    bot.reply_to(message,
        "👋 Salom! Men kuchli AI botman!\n\n"
        "📌 *Buyruqlar:*\n"
        "🤖 /model — Claude model tanlash\n"
        "🔮 /gemini — Gemini modelga o'tish\n"
        "🧠 /claude — Claude modelga o'tish\n"
        "🖼️ /image [tavsif] — Rasm yaratish\n"
        "📊 /presentation [mavzu] — Prezentatsiya\n"
        "🎤 /voice — Ovozli rejim on/off\n"
        "🌐 /lang — Til tanlash\n"
        "ℹ️ /current — Joriy sozlamalar\n"
        "🔄 /update — Botni yangilash\n\n"
        "💬 Yoki shunchaki yozing!",
        parse_mode="Markdown"
    )

# ============================================================
# QOLDA YANGILASH BUYRUG'I
# ============================================================
@bot.message_handler(commands=['update'])
def manual_update(message):
    if GITHUB_RAW_URL and "YOUR_USERNAME" not in GITHUB_RAW_URL:
        msg = bot.reply_to(message, "🔍 Yangilanish tekshirilmoqda...")
        
        remote = get_remote_version()
        local = get_local_version()
        
        if remote is None:
            bot.edit_message_text(
                "❌ GitHub ga ulanib bo'lmadi!\nInternet aloqasini tekshiring.",
                message.chat.id, msg.message_id
            )
            return
        
        if remote.strip() != local.strip():
            bot.edit_message_text(
                "🆕 *Yangi versiya topildi!*\nYangilanmoqda... Bot 5 soniyada qayta ishga tushadi!",
                message.chat.id, msg.message_id,
                parse_mode="Markdown"
            )
            time.sleep(2)
            apply_update(remote)
        else:
            bot.edit_message_text(
                "✅ *Bot allaqachon so'nggi versiyada!*\nYangilanish shart emas.",
                message.chat.id, msg.message_id,
                parse_mode="Markdown"
            )
    else:
        bot.reply_to(message,
            "⚠️ *GitHub URL sozlanmagan!*\n\n"
            "`GITHUB_RAW_URL` ni `bot.py` da to'ldiring.",
            parse_mode="Markdown"
        )

# ============================================================
# JORIY SOZLAMALAR
# ============================================================
@bot.message_handler(commands=['current'])
def current_info(message):
    s = get_user_settings(message.from_user.id)
    voice = "✅ Yoqilgan" if s["voice_mode"] else "❌ O'chirilgan"
    
    if s["ai_engine"] == "claude":
        engine_info = f"🤖 Claude: `{current_model['label']}`"
    else:
        gm = GEMINI_MODELS[s["gemini_model"]]
        engine_info = f"🔮 Gemini: `{gm['label']}`"
    
    update_status = "✅ Yoqilgan" if "YOUR_USERNAME" not in GITHUB_RAW_URL else "❌ Sozlanmagan"
    
    bot.reply_to(message,
        f"⚙️ *Joriy sozlamalar:*\n\n"
        f"{engine_info}\n"
        f"🎤 Ovoz: {voice}\n"
        f"🌐 Til: `{s['language']}`\n"
        f"🔄 Auto-update: {update_status}",
        parse_mode="Markdown"
    )

# ============================================================
# AI ENGINE TANLASH
# ============================================================
@bot.message_handler(commands=['claude'])
def switch_claude(message):
    s = get_user_settings(message.from_user.id)
    s["ai_engine"] = "claude"
    
    markup = telebot.types.InlineKeyboardMarkup()
    markup.add(telebot.types.InlineKeyboardButton("⚡ Haiku",  callback_data="model_haiku"))
    markup.add(telebot.types.InlineKeyboardButton("🔥 Sonnet", callback_data="model_sonnet"))
    markup.add(telebot.types.InlineKeyboardButton("💎 Opus",   callback_data="model_opus"))
    bot.reply_to(message, "🤖 Claude modelni tanlang:", reply_markup=markup)

@bot.message_handler(commands=['gemini'])
def switch_gemini(message):
    s = get_user_settings(message.from_user.id)
    s["ai_engine"] = "gemini"
    
    markup = telebot.types.InlineKeyboardMarkup()
    markup.add(telebot.types.InlineKeyboardButton(
        "⚡ Gemini Flash (Tez & Bepul)", callback_data="gemini_flash"))
    markup.add(telebot.types.InlineKeyboardButton(
        "🔥 Gemini Flash Exp",           callback_data="gemini_pro"))
    markup.add(telebot.types.InlineKeyboardButton(
        "💎 Gemini 1.5 Pro",             callback_data="gemini_gemini15"))
    bot.reply_to(message, "🔮 Gemini modelni tanlang:", reply_markup=markup)

@bot.message_handler(commands=['model'])
def choose_model(message):
    markup = telebot.types.InlineKeyboardMarkup()
    markup.add(telebot.types.InlineKeyboardButton("⚡ Haiku",  callback_data="model_haiku"))
    markup.add(telebot.types.InlineKeyboardButton("🔥 Sonnet", callback_data="model_sonnet"))
    markup.add(telebot.types.InlineKeyboardButton("💎 Opus",   callback_data="model_opus"))
    bot.reply_to(message, "🤖 Claude modelni tanlang:", reply_markup=markup)

@bot.callback_query_handler(func=lambda c: c.data.startswith("model_"))
def model_selected(call):
    global current_model
    key = call.data.split("_")[1]
    current_model = CLAUDE_MODELS[key]
    s = get_user_settings(call.from_user.id)
    s["ai_engine"] = "claude"
    bot.answer_callback_query(call.id, f"✅ {current_model['label']} tanlandi!")
    bot.edit_message_text(
        f"✅ *Claude model o'zgartirildi:*\n{current_model['label']}",
        call.message.chat.id,
        call.message.message_id,
        parse_mode="Markdown"
    )

@bot.callback_query_handler(func=lambda c: c.data.startswith("gemini_"))
def gemini_selected(call):
    parts = call.data.split("_", 1)
    key = parts[1]
    s = get_user_settings(call.from_user.id)
    s["gemini_model"] = key
    s["ai_engine"] = "gemini"
    gm = GEMINI_MODELS[key]
    bot.answer_callback_query(call.id, f"✅ {gm['label']} tanlandi!")
    bot.edit_message_text(
        f"✅ *Gemini model o'zgartirildi:*\n{gm['label']}",
        call.message.chat.id,
        call.message.message_id,
        parse_mode="Markdown"
    )

# ============================================================
# TIL TANLASH
# ============================================================
@bot.message_handler(commands=['lang'])
def choose_lang(message):
    markup = telebot.types.InlineKeyboardMarkup()
    markup.row(
        telebot.types.InlineKeyboardButton("🇺🇿 O'zbek",  callback_data="lang_uz"),
        telebot.types.InlineKeyboardButton("🇷🇺 Русский", callback_data="lang_ru"),
        telebot.types.InlineKeyboardButton("🇬🇧 English", callback_data="lang_en")
    )
    bot.reply_to(message, "🌐 Tilni tanlang:", reply_markup=markup)

@bot.callback_query_handler(func=lambda c: c.data.startswith("lang_"))
def lang_selected(call):
    lang = call.data.split("_")[1]
    s = get_user_settings(call.from_user.id)
    s["language"] = lang
    names = {"uz": "O'zbek 🇺🇿", "ru": "Русский 🇷🇺", "en": "English 🇬🇧"}
    bot.answer_callback_query(call.id, f"✅ {names[lang]} tanlandi!")
    bot.edit_message_text(
        f"✅ Til: *{names[lang]}*",
        call.message.chat.id,
        call.message.message_id,
        parse_mode="Markdown"
    )

# ============================================================
# OVOZLI REJIM
# ============================================================
@bot.message_handler(commands=['voice'])
def toggle_voice(message):
    s = get_user_settings(message.from_user.id)
    s["voice_mode"] = not s["voice_mode"]
    status = "✅ Yoqildi" if s["voice_mode"] else "❌ O'chirildi"
    bot.reply_to(message, f"🎤 Ovozli rejim: {status}")

def send_voice_response(chat_id, text, lang="uz"):
    try:
        lang_map = {"uz": "uz", "ru": "ru", "en": "en"}
        tts = gTTS(text=text[:3000], lang=lang_map.get(lang, "uz"))
        with tempfile.NamedTemporaryFile(suffix=".mp3", delete=False) as f:
            tts.save(f.name)
            with open(f.name, "rb") as audio:
                bot.send_voice(chat_id, audio)
        os.unlink(f.name)
    except Exception as e:
        bot.send_message(chat_id, f"❌ Ovoz xatoligi: {e}")

# ============================================================
# RASM GENERATSIYA — GEMINI (Imagen 3)
# ============================================================
@bot.message_handler(commands=['image'])
def generate_image(message):
    prompt = message.text.replace('/image', '').strip()

    if not prompt:
        bot.reply_to(message,
            "🖼️ Rasm tavsifini yozing:\n"
            "Masalan: `/image Ko'k osmon ostida tog' manzarasi`",
            parse_mode="Markdown"
        )
        return

    msg = bot.reply_to(message, "🎨 Rasm yaratilmoqda... (Imagen 3)")

    try:
        imagen_client = genai.Client(api_key=GEMINI_API_KEY)
        result = imagen_client.models.generate_images(
            model="imagen-3.0-generate-002",
            prompt=prompt,
            config=types.GenerateImagesConfig(
                number_of_images=1,
                aspect_ratio="1:1"
            )
        )

        image_bytes = result.generated_images[0].image.image_bytes

        with tempfile.NamedTemporaryFile(suffix=".png", delete=False) as f:
            f.write(image_bytes)
            f.flush()
            with open(f.name, "rb") as img_file:
                bot.send_photo(
                    message.chat.id,
                    img_file,
                    caption=f"🖼️ *{prompt}*\n\n_Imagen 3 tomonidan yaratildi_",
                    parse_mode="Markdown"
                )
        os.unlink(f.name)
        bot.delete_message(message.chat.id, msg.message_id)

    except Exception as e:
        bot.edit_message_text(
            f"❌ Rasm yaratishda xatolik: {e}\n\n"
            f"💡 Imagen 3 API ni yoqish uchun:\n"
            f"aistudio.google.com → Imagen → Enable",
            message.chat.id, msg.message_id
        )

# ============================================================
# PREZENTATSIYA YARATISH
# ============================================================
@bot.message_handler(commands=['presentation'])
def create_presentation(message):
    topic = message.text.replace('/presentation', '').strip()

    if not topic:
        bot.reply_to(message,
            "📊 Mavzuni yozing:\n"
            "Masalan: `/presentation Sun'iy intellekt va kelajak`",
            parse_mode="Markdown"
        )
        return

    msg = bot.reply_to(message, "📊 Prezentatsiya tayyorlanmoqda...")
    s = get_user_settings(message.from_user.id)

    try:
        prompt = f"""
        "{topic}" mavzusida 6 ta slaydli prezentatsiya uchun JSON formatida kontent tayyorla.
        
        Faqat quyidagi JSON formatida qaytarishing shart, boshqa hech narsa yo'q:
        {{
            "title": "Prezentatsiya sarlavhasi",
            "slides": [
                {{
                    "title": "Slayd sarlavhasi",
                    "points": ["nuqta 1", "nuqta 2", "nuqta 3", "nuqta 4"]
                }}
            ]
        }}
        """

        if s["ai_engine"] == "gemini":
            gm_name = GEMINI_MODELS[s["gemini_model"]]["name"]
            resp = client.models.generate_content(
                model=gm_name,
                contents=prompt
            )
            content = resp.text.strip()
        else:
            resp = claude.messages.create(
                model=current_model["name"],
                max_tokens=2000,
                messages=[{"role": "user", "content": prompt}]
            )
            content = resp.content[0].text.strip()

        # JSON tozalash
        if "```" in content:
            content = content.split("```")[1]
            if content.startswith("json"):
                content = content[4:]
            content = content.split("```")[0]

        data = json.loads(content.strip())

        # === PPTX YARATISH ===
        prs = Presentation()
        prs.slide_width  = Inches(13.33)
        prs.slide_height = Inches(7.5)

        BLUE   = RGBColor(0x1F, 0x4E, 0x79)
        WHITE  = RGBColor(0xFF, 0xFF, 0xFF)
        YELLOW = RGBColor(0xFF, 0xC0, 0x00)
        LGRAY  = RGBColor(0xF2, 0xF2, 0xF2)

        # 1-slayd: Title
        slide = prs.slides.add_slide(prs.slide_layouts[6])
        bg = slide.background
        bg.fill.solid()
        bg.fill.fore_color.rgb = BLUE

        tb = slide.shapes.add_textbox(Inches(1), Inches(2.5), Inches(11.33), Inches(2))
        tf = tb.text_frame
        tf.word_wrap = True
        p = tf.paragraphs[0]
        p.text = data["title"]
        p.font.size = Pt(40)
        p.font.bold = True
        p.font.color.rgb = WHITE
        p.alignment = 2

        line = slide.shapes.add_shape(1, Inches(3), Inches(4.8), Inches(7.33), Pt(4))
        line.fill.solid()
        line.fill.fore_color.rgb = YELLOW
        line.line.fill.background()

        # Slaydlar
        for i, sd in enumerate(data["slides"]):
            sl = prs.slides.add_slide(prs.slide_layouts[6])
            bg2 = sl.background
            bg2.fill.solid()
            bg2.fill.fore_color.rgb = LGRAY if i % 2 == 0 else WHITE

            hdr = sl.shapes.add_shape(1, Inches(0), Inches(0), Inches(13.33), Inches(1.4))
            hdr.fill.solid()
            hdr.fill.fore_color.rgb = BLUE
            hdr.line.fill.background()

            tbox = sl.shapes.add_textbox(Inches(0.3), Inches(0.15), Inches(12.73), Inches(1.1))
            p2 = tbox.text_frame.paragraphs[0]
            p2.text = sd["title"]
            p2.font.size = Pt(26)
            p2.font.bold = True
            p2.font.color.rgb = WHITE

            cbox = sl.shapes.add_textbox(Inches(0.8), Inches(1.7), Inches(11.5), Inches(5.5))
            ctf = cbox.text_frame
            ctf.word_wrap = True

            for j, point in enumerate(sd["points"]):
                cp = ctf.paragraphs[0] if j == 0 else ctf.add_paragraph()
                cp.text = f"▶  {point}"
                cp.font.size = Pt(18)
                cp.font.color.rgb = RGBColor(0x1F, 0x1F, 0x1F)
                cp.space_before = Pt(12)

        # Yuborish
        with tempfile.NamedTemporaryFile(suffix=".pptx", delete=False) as f:
            prs.save(f.name)
            with open(f.name, "rb") as pf:
                bot.send_document(
                    message.chat.id,
                    pf,
                    caption=f"📊 *{topic}*\n\n✅ {len(data['slides'])} ta slayd tayyor!",
                    parse_mode="Markdown",
                    visible_file_name=f"{topic[:30]}.pptx"
                )
        os.unlink(f.name)
        bot.delete_message(message.chat.id, msg.message_id)

    except Exception as e:
        bot.edit_message_text(f"❌ Xatolik: {e}", message.chat.id, msg.message_id)

# ============================================================
# ODDIY MATN XABARI
# ============================================================
@bot.message_handler(func=lambda message: True)
def handle_message(message):
    s = get_user_settings(message.from_user.id)

    try:
        bot.send_chat_action(message.chat.id, 'typing')

        lang_prompt = {
            "uz": "O'zbek tilida javob ber.",
            "ru": "Отвечай на русском языке.",
            "en": "Answer in English."
        }
        full_prompt = f"{lang_prompt.get(s['language'], '')}\n\n{message.text}"

        # === GEMINI ===
        if s["ai_engine"] == "gemini":
            gm_name = GEMINI_MODELS[s["gemini_model"]]["name"]
            gm = GEMINI_MODELS[s["gemini_model"]]
            resp = client.models.generate_content(
                model=gm_name,
                contents=full_prompt
            )
            reply_text = resp.text
            footer = f"\n\n_🔮 {gm['label']}_"

        # === CLAUDE ===
        else:
            resp = claude.messages.create(
                model=current_model["name"],
                max_tokens=1024,
                messages=[{"role": "user", "content": full_prompt}]
            )
            reply_text = resp.content[0].text
            footer = f"\n\n_🤖 {current_model['label']}_"

        if s["voice_mode"]:
            bot.reply_to(message, reply_text + footer, parse_mode="Markdown")
            send_voice_response(message.chat.id, reply_text, s["language"])
        else:
            bot.reply_to(message, reply_text + footer, parse_mode="Markdown")

    except Exception as e:
        bot.reply_to(message, f"❌ Xatolik: {str(e)}")

# ============================================================
# ISHGA TUSHIRISH
# ============================================================
if __name__ == "__main__":
    print("🤖 Bot ishga tushdi!")
    print(f"🔄 Auto-update: har {UPDATE_INTERVAL//60} daqiqada tekshiriladi")
    
    # Auto-update ni boshlash
    start_auto_update()
    
    # Botni ishga tushirish
    bot.polling(none_stop=True, timeout=60)