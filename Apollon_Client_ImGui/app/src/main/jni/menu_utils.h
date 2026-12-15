#include "Images/death_icon.h"
#include "Images/heart_icon.h"
#include "Images/heart_blink_icon.h"

#include "Images/Platforms/android_icon.h"
#include "Images/Platforms/ios_icon.h"
#include "Images/Platforms/linux_icon.h"
#include "Images/Platforms/macos_icon.h"
#include "Images/Platforms/nx_icon.h"
#include "Images/Platforms/ps_icon.h"
#include "Images/Platforms/windows_icon.h"
#include "Images/Platforms/xbox_icon.h"

float calculateResolutionX(int screenWidth, int baseWidth) {
    float scale = static_cast<float>(screenWidth) / baseWidth;
    return scale;
}

float calculateResolutionScale(int screenWidth, int screenHeight, int baseWidth, int baseHeight) {
   if (screenWidth == baseWidth && screenHeight == baseHeight) {
     return 1.0f;
   }

   float scaleWidth = static_cast<float>(screenWidth) / baseWidth;
   float scaleHeight = static_cast<float>(screenHeight) / baseHeight;
   float newScale = std::min(scaleWidth, scaleHeight);
   return newScale;
}
     

void DrawSeparatorToWindowEdge(const ImVec2& verticalLineEnd, float verticalPadding) {
  ImGuiWindow *window = ImGui::GetCurrentWindow();
  if (window == nullptr)
    return;
	float separatorThickness = 2.0f * scaleGlobal;

  ImGui::Dummy(ImVec2(0.0f, verticalPadding));

  ImVec2 separatorStart = ImVec2(verticalLineEnd.x, ImGui::GetItemRectMin().y + verticalPadding / 2.0f);

  float availableWidth = window->Size.x - (separatorStart.x - window->Pos.x);
  ImVec2 separatorEnd = ImVec2(separatorStart.x + availableWidth, separatorStart.y);

  window->DrawList->AddLine(separatorStart, separatorEnd, ImGui::GetColorU32(ImGuiCol_Separator), separatorThickness);
}

GLuint CreateTextureFromMemoryPNG(const unsigned char* png_data, int png_size) {
    int width, height, channels;
    if (!png_data || png_size <= 0 ||
        !stbi_info_from_memory(png_data, png_size, &width, &height, &channels) ||
        width <= 0 || height <= 0 || (uint64_t)width * height > 16ull * 1024 * 1024) return 0;
    unsigned char* img_data = stbi_load_from_memory(png_data, png_size, &width, &height, &channels, STBI_rgb_alpha);

    if (!img_data) {
        return 0;
    }

    // stb devuelve cuatro canales porque pedimos STBI_rgb_alpha, incluso
    // cuando el archivo original era JPG (3) o gris (1/2).
    GLint maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    if (width > maxSize || height > maxSize) {
        stbi_image_free(img_data);
        return 0;
    }
    GLint prevTexture = 0, prevUnpack = 0, prevRow = 0, prevSkipRows = 0, prevSkipPixels = 0, prevPbo = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTexture);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevUnpack);
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &prevRow);
    glGetIntegerv(GL_UNPACK_SKIP_ROWS, &prevSkipRows);
    glGetIntegerv(GL_UNPACK_SKIP_PIXELS, &prevSkipPixels);
    glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &prevPbo);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    while (glGetError() != GL_NO_ERROR) {}
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, img_data);
    if (glGetError() != GL_NO_ERROR) {
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }
    glBindTexture(GL_TEXTURE_2D, prevTexture);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, prevPbo);
    glPixelStorei(GL_UNPACK_ALIGNMENT, prevUnpack);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, prevRow);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, prevSkipRows);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, prevSkipPixels);

    stbi_image_free(img_data);

    return textureID;
}

struct Point {
    ImVec2 position;
    ImVec2 velocity;
    float radius;
};

float randomFloat(float min, float max) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> distrib(min, max);
    return distrib(gen);
}

static std::vector<Point> points;

// Red de puntos animada detras del menu. Color y velocidad salen del tema;
// con las animaciones apagadas los puntos quedan quietos.
void BackGroundDots(int numberOfDots, float minimumSize, float maximumSize, float connectionDistance) {
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 windowSize = ImGui::GetIO().DisplaySize;
    GatyoPalette palette = GatyoGetPalette();

    float deltaTime = uiAnimations ? ImGui::GetIO().DeltaTime * uiAnimSpeed : 0.0f;

    points.erase(std::remove_if(points.begin(), points.end(), [&](const Point& p) {
        return (p.position.x < 0 - p.radius || p.position.x > windowSize.x + p.radius ||
                p.position.y < 0 - p.radius || p.position.y > windowSize.y + p.radius);
    }), points.end());

    if ((int)points.size() > numberOfDots) points.resize(numberOfDots);
    while ((int)points.size() < numberOfDots) {
        Point newPoint;
        newPoint.position.x = randomFloat(0, windowSize.x);
        newPoint.position.y = randomFloat(0, windowSize.y);
        newPoint.velocity.x = randomFloat(-0.5f, 0.5f);
        newPoint.velocity.y = randomFloat(-0.5f, 0.5f);
        newPoint.radius = randomFloat(minimumSize, maximumSize);
        points.push_back(newPoint);
    }

    float intensity = ImClamp(uiBgIntensity, 0.1f, 1.0f);
    ImU32 dotColor = GatyoU32(GatyoAlpha(palette.muted, 0.45f * intensity));
    for (int i = 0; i < points.size(); ++i) {
        points[i].position.x += points[i].velocity.x * deltaTime * 100;
        points[i].position.y += points[i].velocity.y * deltaTime * 100;

        if (points[i].position.x < 0 || points[i].position.x > windowSize.x) {
            points[i].velocity.x *= -1;
        }
        if (points[i].position.y < 0 || points[i].position.y > windowSize.y) {
            points[i].velocity.y *= -1;
        }

        draw_list->AddCircleFilled(points[i].position, points[i].radius, dotColor);

        for (int j = i + 1; j < points.size(); ++j) {
            float dx = points[i].position.x - points[j].position.x;
            float dy = points[i].position.y - points[j].position.y;
            float distance = std::sqrt(dx * dx + dy * dy);

            if (distance < connectionDistance) {
                float alpha = (1.0f - (distance / connectionDistance)) * 0.55f * intensity;
                draw_list->AddLine(points[i].position, points[j].position, GatyoU32(GatyoAlpha(palette.accent, alpha)), 1.0f);
            }
        }
    }
}

struct ColoredText {
    std::string text;
    ImVec4 color;
    bool bold;
};

// `baseColor` es el color sin codigo de formato (y el que restaura §r).
std::vector<ColoredText> convertMinecraftColorsToImGui(const std::string& text, ImVec4 baseColor = GatyoGetPalette().text) {
    std::vector<ColoredText> result;
    std::string currentText;
    ImVec4 currentColor = baseColor;
    bool currentBold = false;
    
    std::map<char, ImVec4> colorMap = {
        {'0', ImVec4(0.0f, 0.0f, 0.0f, 1.0f)},
        {'1', ImVec4(0.0f, 0.0f, 0.66f, 1.0f)},
        {'2', ImVec4(0.0f, 0.66f, 0.0f, 1.0f)},
        {'3', ImVec4(0.0f, 0.66f, 0.66f, 1.0f)},
        {'4', ImVec4(0.66f, 0.0f, 0.0f, 1.0f)},
        {'5', ImVec4(0.66f, 0.0f, 0.66f, 1.0f)},
        {'6', ImVec4(1.0f, 0.66f, 0.0f, 1.0f)},
        {'7', ImVec4(0.66f, 0.66f, 0.66f, 1.0f)},
        {'8', ImVec4(0.33f, 0.33f, 0.33f, 1.0f)},
        {'9', ImVec4(0.33f, 0.33f, 1.0f, 1.0f)},
        {'a', ImVec4(0.33f, 1.0f, 0.33f, 1.0f)},
        {'b', ImVec4(0.33f, 1.0f, 1.0f, 1.0f)},
        {'c', ImVec4(1.0f, 0.33f, 0.33f, 1.0f)},
        {'d', ImVec4(1.0f, 0.33f, 1.0f, 1.0f)},
        {'e', ImVec4(1.0f, 1.0f, 0.33f, 1.0f)},
        {'f', ImVec4(1.0f, 1.0f, 1.0f, 1.0f)},
        {'r', ImVec4(1.0f, 1.0f, 1.0f, 1.0f)},
        {'g', ImVec4(0.86666667f, 0.83921569f, 0.01960784f, 1.0f)},
        {'h', ImVec4(0.89019608f, 0.83137255f, 0.81960784f, 1.0f)},
        {'i', ImVec4(0.80784314f, 0.79215686f, 0.79215686f, 1.0f)},
        {'j', ImVec4(0.26666667f, 0.22745098f, 0.23137255f, 1.0f)},
        {'m', ImVec4(0.59215686f, 0.08627451f, 0.02745098f, 1.0f)},
        {'n', ImVec4(0.70588235f, 0.40784314f, 0.30196078f, 1.0f)},
        {'p', ImVec4(0.87058824f, 0.69411765f, 0.17647059f, 1.0f)},
        {'q', ImVec4(0.27843137f, 0.62745098f, 0.21176471f, 1.0f)},
        {'s', ImVec4(0.17254902f, 0.72941176f, 0.65882353f, 1.0f)},
        {'t', ImVec4(0.12941176f, 0.28627451f, 0.48235294f, 1.0f)},
        {'u', ImVec4(0.60392157f, 0.36078431f, 0.77647059f, 1.0f)}
    };

    for (size_t i = 0; i < text.length(); ++i) {
        if (text[i] == '\n') {
            if (!currentText.empty()) {
                result.push_back({currentText, currentColor, currentBold});
                currentText.clear();
            }
            result.push_back({"\n", currentColor, currentBold});
        }
        else if (text[i] == '\xC2' && i + 1 < text.length() && text[i + 1] == '\xA7') {
            if (!currentText.empty()) {
                result.push_back({currentText, currentColor, currentBold});
                currentText.clear();
            }

            if (i + 2 < text.length()) {
                unsigned char next = (unsigned char)text[i + 2];
                if (next >= 0x80) {
                    // "§" seguido de un caracter de varios bytes (letras de
                    // otras fuentes): no es un codigo, se quita el § y el
                    // caracter queda entero. Antes se copiaba un solo byte y el
                    // resto del texto quedaba como UTF-8 roto.
                    i += 1;
                    continue;
                }
                char formatCode = tolower(next);
             
                switch (formatCode) {
                    case 'l':
                        currentBold = true;
                        break;
                    case 'r':
                        currentColor = baseColor;
                        currentBold = false;
                        break;
                    case 'k': case 'o':
                        break;  // ofuscado e italica: no se dibujan
                    default:
                        auto it = colorMap.find(formatCode);
                        if (it != colorMap.end()) {
                            currentColor = it->second;
                        } else {
                            currentText += "§";
                            currentText += text[i + 2];
                        }
                        break;
                }
                i += 2;
            } else {
                i += 1;
            }
        } else {
            currentText += text[i];
        }
    }

    if (!currentText.empty()) {
        result.push_back({currentText, currentColor, currentBold});
    }

    return result;
}

// ---------------------------------------------------------------------------
// Letras de "otras fuentes" (nombres de items, chat de servidores): small caps
// (ꜱʜᴜʟᴋᴇʀ, lo que escribe el modulo Chat), letras matematicas (𝐒𝐡𝐮𝐥𝐤𝐞𝐫,
// 𝓢𝓱𝓾𝓵𝓴𝓮𝓻), circulos, ancho completo, etc. La fuente del overlay no trae esos
// glifos (y los de mas de 16 bits ni se pueden cargar), asi que salian como
// "?". Cada caracter que la fuente no tiene se cambia por su letra normal; si
// no tiene equivalente, se quita (glifos privados de resource packs, emojis).
// ---------------------------------------------------------------------------
static unsigned GatyoDecodeUtf8(const char*& p, const char* end) {
    unsigned char c = (unsigned char)*p;
    int len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    if (p + len > end) len = 1;
    unsigned cp = len == 1 ? c : len == 2 ? c & 0x1F : len == 3 ? c & 0x0F : c & 0x07;
    for (int i = 1; i < len; i++) {
        unsigned char cc = (unsigned char)p[i];
        if ((cc & 0xC0) != 0x80) { len = 1; cp = 0xFFFD; break; }
        cp = (cp << 6) | (cc & 0x3F);
    }
    p += len;
    return cp;
}

static void GatyoAppendUtf8(std::string& out, unsigned cp) {
    if (cp < 0x80) out += (char)cp;
    else if (cp < 0x800) { out += (char)(0xC0 | cp >> 6); out += (char)(0x80 | (cp & 0x3F)); }
    else if (cp < 0x10000) { out += (char)(0xE0 | cp >> 12); out += (char)(0x80 | (cp >> 6 & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
    else { out += (char)(0xF0 | cp >> 18); out += (char)(0x80 | (cp >> 12 & 0x3F)); out += (char)(0x80 | (cp >> 6 & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
}

// Letra o numero ASCII que representa `cp`, o 0 si no hay.
static char GatyoFancyToAscii(unsigned cp) {
    // small caps y letras modificadoras sueltas
    static const struct { unsigned cp; char c; } kSingles[] = {
        {0x1D00, 'A'}, {0x0299, 'B'}, {0x1D04, 'C'}, {0x1D05, 'D'}, {0x1D07, 'E'}, {0xA730, 'F'}, {0x0262, 'G'},
        {0x029C, 'H'}, {0x026A, 'I'}, {0x1D0A, 'J'}, {0x1D0B, 'K'}, {0x029F, 'L'}, {0x1D0D, 'M'}, {0x0274, 'N'},
        {0x1D0F, 'O'}, {0x1D18, 'P'}, {0x01EB, 'Q'}, {0x0280, 'R'}, {0xA731, 'S'}, {0x1D1B, 'T'}, {0x1D1C, 'U'},
        {0x1D20, 'V'}, {0x1D21, 'W'}, {0x028F, 'Y'}, {0x1D22, 'Z'}, {0x1D19, 'R'}, {0x1D0E, 'N'},
        {0x1D43, 'a'}, {0x1D47, 'b'}, {0x1D9C, 'c'}, {0x1D48, 'd'}, {0x1D49, 'e'}, {0x1DA0, 'f'}, {0x1D4D, 'g'},
        {0x02B0, 'h'}, {0x2071, 'i'}, {0x02B2, 'j'}, {0x1D4F, 'k'}, {0x02E1, 'l'}, {0x1D50, 'm'}, {0x207F, 'n'},
        {0x1D52, 'o'}, {0x1D56, 'p'}, {0x02B3, 'r'}, {0x02E2, 's'}, {0x1D57, 't'}, {0x1D58, 'u'}, {0x1D5B, 'v'},
        {0x02B7, 'w'}, {0x02E3, 'x'}, {0x02B8, 'y'}, {0x1DBB, 'z'},
        // letras de Letterlike Symbols que ocupan los huecos de las matematicas
        {0x2102, 'C'}, {0x210A, 'g'}, {0x210B, 'H'}, {0x210C, 'H'}, {0x210D, 'H'}, {0x210E, 'h'}, {0x2110, 'I'},
        {0x2111, 'I'}, {0x2112, 'L'}, {0x2113, 'l'}, {0x2115, 'N'}, {0x2119, 'P'}, {0x211A, 'Q'}, {0x211B, 'R'},
        {0x211C, 'R'}, {0x211D, 'R'}, {0x2124, 'Z'}, {0x2128, 'Z'}, {0x212C, 'B'}, {0x212D, 'C'}, {0x212F, 'e'},
        {0x2130, 'E'}, {0x2131, 'F'}, {0x2133, 'M'}, {0x2134, 'o'}, {0x2139, 'i'},
        {0x24EA, '0'},
    };
    for (const auto& e : kSingles) if (e.cp == cp) return e.c;
    if (cp >= 0xFF01 && cp <= 0xFF5E) return (char)(cp - 0xFF01 + 0x21);           // ancho completo
    if (cp >= 0x24B6 && cp <= 0x24CF) return (char)('A' + cp - 0x24B6);             // Ⓐ
    if (cp >= 0x24D0 && cp <= 0x24E9) return (char)('a' + cp - 0x24D0);             // ⓐ
    if (cp >= 0x2460 && cp <= 0x2468) return (char)('1' + cp - 0x2460);             // ①
    if (cp >= 0x249C && cp <= 0x24B5) return (char)('a' + cp - 0x249C);             // ⒜
    if (cp >= 0x1D400 && cp <= 0x1D6A3) {                                           // letras matematicas
        unsigned i = (cp - 0x1D400) % 52;
        return (char)(i < 26 ? 'A' + i : 'a' + i - 26);
    }
    if (cp >= 0x1D7CE && cp <= 0x1D7FF) return (char)('0' + (cp - 0x1D7CE) % 10);  // digitos matematicos
    if (cp >= 0x1F130 && cp <= 0x1F149) return (char)('A' + cp - 0x1F130);          // 🄰
    if (cp >= 0x1F150 && cp <= 0x1F169) return (char)('A' + cp - 0x1F150);          // 🅐
    if (cp >= 0x1F170 && cp <= 0x1F189) return (char)('A' + cp - 0x1F170);          // 🅰
    if (cp >= 0x1F1E6 && cp <= 0x1F1FF) return (char)('A' + cp - 0x1F1E6);          // indicadores regionales
    return 0;
}

std::string GatyoPlainGlyphs(const std::string& text) {
    ImFont* font = ImGui::GetFont();
    std::string out;
    out.reserve(text.size());
    const char* p = text.c_str();
    const char* end = p + text.size();
    while (p < end) {
        const char* start = p;
        unsigned cp = GatyoDecodeUtf8(p, end);
        bool have = cp < 0x80 || (cp <= 0xFFFF && font && font->FindGlyphNoFallback((ImWchar)cp));
        if (have && cp != 0xFFFD) {
            out.append(start, p - start);
            continue;
        }
        if (char c = GatyoFancyToAscii(cp)) out += c;
        else if (cp == 0xFFFD) out += '?';
        // el resto (combinantes, privados, emojis) se quita
    }
    return out;
}

void ImGuiColoredText(const std::string& minecraftText, ImVec4 baseColor = GatyoGetPalette().text) {
    std::vector<ColoredText> coloredText = convertMinecraftColorsToImGui(minecraftText, baseColor);

    for (const auto& ct : coloredText) {
        if (ct.text == "\n") {
            ImGui::NewLine();
        } else {
            ImGui::TextColored(ct.color, "%s", ct.text.c_str());
            ImGui::SameLine(0,0);
        }
    }
}

enum NotifyKind { NOTIFY_INFO, NOTIFY_ON, NOTIFY_OFF, NOTIFY_ERROR };

struct Notification {
    std::string text;
    double start_time;
    double duration;
    bool is_fading_out;
    int kind;
};

static std::vector<Notification> g_notifications;

void Notify(const std::string& text, int kind = NOTIFY_INFO) {
    if (!notifEnabled) return;
    Notification notification;
    notification.text = text;
    notification.start_time = ImGui::GetTime();
    notification.duration = notifDuration;
    notification.is_fading_out = false;
    notification.kind = kind;
    g_notifications.push_back(notification);
    if (g_notifications.size() > 6) g_notifications.erase(g_notifications.begin());
}

// Tarjetas rectangulares de vidrio con filo de color segun el tipo y una
// barra inferior que marca el tiempo restante.
void RenderNotifications() {
    GatyoPalette palette = GatyoGetPalette();
    float margin = 14.0f * scaleGlobal;
    float notification_height = 54.0f * scaleGlobal;
    float notification_spacing = 6.0f * scaleGlobal;
    float pad = 14.0f * scaleGlobal;
    float edge = 4.0f * scaleGlobal;
    float fade = uiAnimations ? 0.35f / ImMax(uiAnimSpeed, 0.05f) : 0.0f;

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImDrawList* draw_list = ImGui::GetForegroundDrawList(viewport);
    ImVec2 work_pos = viewport->WorkPos;
    double now = ImGui::GetTime();

    int slot = 0;
    for (int i = (int)g_notifications.size() - 1; i >= 0; --i, ++slot) {
        Notification& notification = g_notifications[i];
        double elapsed_time = now - notification.start_time;

        float slide = GatyoTransition(notification.start_time, 0.28f);
        float fade_out = 1.0f;
        if (elapsed_time > notification.duration) {
            notification.is_fading_out = true;
            fade_out = fade > 0.0f ? 1.0f - ImSaturate((float)(elapsed_time - notification.duration) / fade) : 0.0f;
        }
        float alpha = fade_out * (uiAnimations ? slide : 1.0f);

        ImVec4 kindColor = palette.accent;
        if (notification.kind == NOTIFY_OFF) kindColor = palette.muted;
        if (notification.kind == NOTIFY_ERROR) kindColor = GatyoState::Danger;

        float textWidth = ImGui::CalcTextSize(notification.text.c_str()).x;
        float width = ImMax(320.0f * calcResX, textWidth + pad * 2.0f + edge);
        float y_offset = (notification_height + notification_spacing) * slot;
        float x = work_pos.x + screenWidth - margin - width + (1.0f - slide) * (width + margin);
        float y = notifPosition == 1
            ? work_pos.y + margin + y_offset
            : work_pos.y + screenHeight - margin - notification_height - y_offset;

        ImVec2 min(x, y);
        ImVec2 max(x + width, y + notification_height);
        bool liquid = GatyoLiquid::Paint(draw_list,min,max,GatyoU32(GatyoAlpha(palette.panel,alpha)),18*scaleGlobal,GatyoMaterial::Surface);
        if (!liquid) draw_list->AddRectFilled(min, max, GatyoU32(GatyoAlpha(palette.panel, ImMin(1.0f, uiGlassOpacity + 0.08f) * alpha)));
        if (!liquid) draw_list->AddRect(min, max, GatyoU32(GatyoAlpha(palette.border, 0.8f * alpha)));
        if (liquid) draw_list->AddRectFilled(ImVec2(min.x+7*scaleGlobal,min.y+12*scaleGlobal),ImVec2(min.x+10*scaleGlobal,max.y-12*scaleGlobal),GatyoU32(GatyoAlpha(kindColor,alpha)),2*scaleGlobal);
        else draw_list->AddRectFilled(min, ImVec2(min.x + edge, max.y), GatyoU32(GatyoAlpha(kindColor, alpha)));

        float remaining = 1.0f - ImSaturate((float)(elapsed_time / notification.duration));
        float barHeight = ImMax(1.0f, 2.0f * scaleGlobal);
        if (liquid) draw_list->AddRectFilled(ImVec2(min.x+14*scaleGlobal,max.y-6*scaleGlobal),ImVec2(min.x+14*scaleGlobal+(width-28*scaleGlobal)*remaining,max.y-4*scaleGlobal),GatyoU32(GatyoAlpha(kindColor,.6f*alpha)),scaleGlobal);
        else draw_list->AddRectFilled(ImVec2(min.x + edge, max.y - barHeight), ImVec2(min.x + edge + (width - edge) * remaining, max.y),
                                 GatyoU32(GatyoAlpha(kindColor, 0.6f * alpha)));

        float textY = min.y + (notification_height - ImGui::GetFontSize()) * 0.5f;
        draw_list->AddText(ImVec2(min.x + edge + pad, textY), GatyoU32(GatyoAlpha(palette.text, alpha)), notification.text.c_str());
    }

    g_notifications.erase(std::remove_if(g_notifications.begin(), g_notifications.end(), [&](const Notification& n) {
        return n.is_fading_out && (now - n.start_time - n.duration) > fade;
    }), g_notifications.end());
}

void DrawBackgroundText(const char* text, float xOffset, float yOffset, ImVec4 textColor, ImVec4 bgColor, float padding = 5.0f) {
	ImVec2 centerPos = ImGui::GetMainViewport()->GetCenter();
	
	ImVec2 position;
	position.x = centerPos.x + xOffset;
	position.y = centerPos.y + yOffset;

	ImVec2 textSize = ImGui::CalcTextSize(text);
	
	ImVec2 rectMin = position;
	ImVec2 rectMax = ImVec2(position.x + textSize.x + padding * 2, position.y + textSize.y + padding * 2);
	
	ImDrawList* drawList = ImGui::GetBackgroundDrawList();
	
	drawList->AddRectFilled(rectMin, rectMax, ImGui::ColorConvertFloat4ToU32(bgColor));

	drawList->AddText(ImVec2(position.x + padding, position.y + padding), ImGui::ColorConvertFloat4ToU32(textColor), text);
}

// Color por vida: con degradado pasa suave de rojo a ambar a verde; sin el,
// conserva la mezcla lineal original.
ImVec4 EspHealthColor(float healthRatio) {
    healthRatio = ImSaturate(healthRatio);
    if (!espHealthGradient) return ImVec4(1.0f - healthRatio, healthRatio, 40 / 255.0f, 1.0f);
    if (healthRatio < 0.5f) return GatyoMix(GatyoState::Danger, GatyoState::Warning, healthRatio * 2.0f);
    return GatyoMix(GatyoState::Warning, GatyoState::Healthy, (healthRatio - 0.5f) * 2.0f);
}

static void EspOutlinedText(ImDrawList* draw_list, float fontSize, ImVec2 pos, ImU32 outline, ImU32 color, const char* text) {
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x - 1, pos.y - 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x + 1, pos.y + 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x - 1, pos.y + 1), outline, text);
    draw_list->AddText(nullptr, fontSize, ImVec2(pos.x + 1, pos.y - 1), outline, text);
    draw_list->AddText(nullptr, fontSize, pos, color, text);
}

// Caja 2D: esquinas o contorno suave, a partir del rectangulo que encierra la
// proyeccion de los 8 vertices del jugador.
static void EspDrawBox2D(ImDrawList* draw_list, ImVec2 min, ImVec2 max, ImU32 color, ImVec4 colorVec, ImU32 outline, float thickness) {
    float outlineThickness = thickness + 3.0f * scaleGlobal;
    if (espBoxStyle == 1) {
        float lx = (max.x - min.x) * 0.28f;
        float ly = (max.y - min.y) * 0.18f;
        ImVec2 corners[4][3] = {
            {ImVec2(min.x, min.y + ly), min, ImVec2(min.x + lx, min.y)},
            {ImVec2(max.x - lx, min.y), ImVec2(max.x, min.y), ImVec2(max.x, min.y + ly)},
            {ImVec2(max.x, max.y - ly), max, ImVec2(max.x - lx, max.y)},
            {ImVec2(min.x + lx, max.y), ImVec2(min.x, max.y), ImVec2(min.x, max.y - ly)},
        };
        for (auto& c : corners) draw_list->AddPolyline(c, 3, outline, 0, outlineThickness);
        for (auto& c : corners) draw_list->AddPolyline(c, 3, color, 0, thickness);
        return;
    }
    // contorno suave: halo que se desvanece hacia afuera
    for (int i = 3; i >= 1; i--) {
        float grow = thickness * 1.6f * i;
        ImVec4 glow = colorVec;
        glow.w *= 0.10f * (4 - i);
        draw_list->AddRect(ImVec2(min.x - grow, min.y - grow), ImVec2(max.x + grow, max.y + grow), GatyoU32(glow), 0.0f, 0, thickness * 1.6f);
    }
    ImVec4 fill = colorVec;
    fill.w *= 0.08f;
    draw_list->AddRectFilled(min, max, GatyoU32(fill));
    draw_list->AddRect(min, max, color, 0.0f, 0, thickness);
}

void RenderESP(ImDrawList* draw_list, vec3_t cameraPos, glm::vec2 axisFov, glm::mat4 viewMatrix) {
    glm::vec2 displaySize = glm::vec2(screenWidth, screenHeight);
    ImVec2 screenCenter = ImVec2(displaySize.x / 2.0f, displaySize.y / 2.0f);
    glm::vec3 camPos = glm::vec3(cameraPos.x, cameraPos.y, cameraPos.z);
    float currentFontSize = ImGui::GetFontSize();
    GatyoPalette palette = GatyoGetPalette();
    float opacity = ImClamp(espOpacity, 0.05f, 1.0f);
    
    static GLint heart_icon = 0;
    if (!heart_icon) heart_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(HeartIcon), sizeof(HeartIcon));
    static GLint heart_blink_icon = 0;
    if (!heart_blink_icon) heart_blink_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(HeartBlinkIcon), sizeof(HeartBlinkIcon));
    
    static GLint android_icon = 0;
    if (!android_icon) android_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(AndroidIcon), sizeof(AndroidIcon));
    static GLint ios_icon = 0;
    if (!ios_icon) ios_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(IOSIcon), sizeof(IOSIcon));
    static GLint linux_icon = 0;
    if (!linux_icon) linux_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(LinuxIcon), sizeof(LinuxIcon));
    static GLint macos_icon = 0;
    if (!macos_icon) macos_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(MacOSIcon), sizeof(MacOSIcon));
    static GLint nx_icon = 0;
    if (!nx_icon) nx_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(NXIcon), sizeof(NXIcon));
    static GLint ps_icon = 0;
    if (!ps_icon) ps_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(PSIcon), sizeof(PSIcon));
    static GLint windows_icon = 0;
    if (!windows_icon) windows_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(WindowsIcon), sizeof(WindowsIcon));
    static GLint xbox_icon = 0;
    if (!xbox_icon) xbox_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(XboxIcon), sizeof(XboxIcon));
    
    ImU32 outlineColor = GatyoU32(GatyoAlpha(GatyoState::Shadow, 0.9f * opacity));

    for (PlayerStruct& player : g_world.players) {
        if (!player.isBot) {
            float correctedPosY = player.position.y - 1.62f;
            float halfYHitBox = player.hitBox.y / 2.0f;
            float halfXHitBox = player.hitBox.x / 2.0f;

            glm::vec2 screenBottom, screenTop;
            bool bottomVisible = OWorldToScreen(camPos, glm::vec3(player.position.x, correctedPosY, player.position.z), screenBottom, axisFov, displaySize, viewMatrix);
            bool topVisible = OWorldToScreen(camPos, glm::vec3(player.position.x, correctedPosY + player.hitBox.y, player.position.z), screenTop, axisFov, displaySize, viewMatrix);

            ImVec4 colorVec = GatyoAlpha(palette.text, 1.0f);
            if (player.isFriend) {
                colorVec = GatyoState::Friend;
            }
            else if (player.isProtected) {
                colorVec = GatyoState::Danger;
            }
            else if (espHealthColor) {
                colorVec = EspHealthColor(player.health / 20.0f);
            }
            else if (espPaletteColor) {
                colorVec = GatyoVisualColor(ImVec2(screenTop.x, screenTop.y));
            }
            colorVec.w = opacity;
            ImU32 currentColor = GatyoU32(colorVec);

            float distance = distanceTo(&cameraPos, &player.position);
            float distanceFactor = espDistanceScale ? ImClamp(12.0f / ImMax(distance, 0.1f), 0.5f, 1.6f) : 1.0f;
            float boxThickness = espThickness * scaleGlobal * distanceFactor;
            float outlineThickness = boxThickness + 3.0f * scaleGlobal;
            
            glm::vec3 points[8] = {
                glm::vec3(player.position.x - halfXHitBox, correctedPosY, player.position.z - halfXHitBox),
                glm::vec3(player.position.x + halfXHitBox, correctedPosY, player.position.z - halfXHitBox),
                glm::vec3(player.position.x + halfXHitBox, correctedPosY, player.position.z + halfXHitBox),
                glm::vec3(player.position.x - halfXHitBox, correctedPosY, player.position.z + halfXHitBox),
                glm::vec3(player.position.x - halfXHitBox, correctedPosY + player.hitBox.y, player.position.z - halfXHitBox),
                glm::vec3(player.position.x + halfXHitBox, correctedPosY + player.hitBox.y, player.position.z - halfXHitBox),
                glm::vec3(player.position.x + halfXHitBox, correctedPosY + player.hitBox.y, player.position.z + halfXHitBox),
                glm::vec3(player.position.x - halfXHitBox, correctedPosY + player.hitBox.y, player.position.z + halfXHitBox)
            };

            glm::vec2 screenPoints[8];
            bool visiblePoints[8];
            
            bool allVisible = true;
            for (int i = 0; i < 8; i++) {
                visiblePoints[i] = OWorldToScreen(camPos, points[i], screenPoints[i], axisFov, displaySize, viewMatrix);
                if (!visiblePoints[i]) {
                    allVisible = false;
                    break;
                }
            }
			
            if (espBox && espBoxStyle == 0) {
                // caja 3D con aristas recortadas: se sigue viendo aunque el jugador quede a medias detras de la camara
                for (auto& e : kGatyoBoxEdges) GatyoLine3D(draw_list, g_view, points[e[0]], points[e[1]], outlineColor, outlineThickness);
                for (auto& e : kGatyoBoxEdges) GatyoLine3D(draw_list, g_view, points[e[0]], points[e[1]], currentColor, boxThickness);
            } else if (allVisible && espBox) {
                {
                    ImVec2 boxMin(screenPoints[0].x, screenPoints[0].y);
                    ImVec2 boxMax = boxMin;
                    for (int i = 1; i < 8; i++) {
                        boxMin.x = ImMin(boxMin.x, screenPoints[i].x);
                        boxMin.y = ImMin(boxMin.y, screenPoints[i].y);
                        boxMax.x = ImMax(boxMax.x, screenPoints[i].x);
                        boxMax.y = ImMax(boxMax.y, screenPoints[i].y);
                    }
                    EspDrawBox2D(draw_list, boxMin, boxMax, currentColor, colorVec, outlineColor, boxThickness);
                }
            }
			
            if (espHealthBar && topVisible && bottomVisible) {
                glm::vec2 headLeft, headRight;
                bool leftVisible = OWorldToScreen(camPos, glm::vec3(player.position.x - halfXHitBox, correctedPosY + player.hitBox.y, player.position.z), headLeft, axisFov, displaySize, viewMatrix);
                bool rightVisible = OWorldToScreen(camPos, glm::vec3(player.position.x + halfXHitBox, correctedPosY + player.hitBox.y, player.position.z), headRight, axisFov, displaySize, viewMatrix);

                if (leftVisible && rightVisible) {
                    float barWidth = 4.0f * scaleGlobal * distanceFactor;
                    float barX = std::min(headLeft.x, headRight.x) - barWidth - 5.0f * scaleGlobal;
                    float barTop = screenTop.y;
                    float barHeight = screenBottom.y - screenTop.y;

                    float healthRatio = ImSaturate(player.health / 20.0f);

                    ImVec4 barColor;
                    if (espHealthGradient) barColor = EspHealthColor(healthRatio);
                    else if (healthRatio > 0.66f) barColor = GatyoState::Healthy;
                    else if (healthRatio > 0.33f) barColor = GatyoState::Warning;
                    else barColor = GatyoState::Danger;
                    barColor.w = opacity;

                    draw_list->AddRectFilled(ImVec2(barX - 1, barTop - 1), ImVec2(barX + barWidth + 1, barTop + barHeight + 1), outlineColor);
                    draw_list->AddRectFilled(ImVec2(barX, barTop), ImVec2(barX + barWidth, barTop + barHeight), GatyoU32(GatyoAlpha(palette.bg, 0.85f * opacity)));
                    draw_list->AddRectFilled(ImVec2(barX, barTop + barHeight * (1.0f - healthRatio)), ImVec2(barX + barWidth, barTop + barHeight), GatyoU32(barColor));
                }
            }

            float verticalSpacing = 45 * scaleGlobal;
            float platformY = screenTop.y - verticalSpacing * 2.1;
            float healthY = screenTop.y - verticalSpacing * 1.5;
            float nametagY = screenTop.y - verticalSpacing;

            if (topVisible) {
                if (espHealth) {
                    std::string healthText = std::to_string(player.health);
                    
                    ImVec4 healthColor = palette.text;
                    if (player.health <= 10) healthColor = GatyoState::Warning;
                    if (player.health <= 5) healthColor = GatyoState::Danger;
                    healthColor.w = opacity;
                    
                    ImVec2 healthTextSize = ImGui::CalcTextSize(healthText.c_str());
                    float iconSize = healthTextSize.y - 10 * scaleGlobal;
                    float totalWidth = healthTextSize.x + ImGui::CalcTextSize(" ").x + iconSize;
                    
                    float centerX = screenTop.x;
                    float startX = centerX - (totalWidth / 2.0f);
                    
                    float textX = startX;
                    float iconX = textX + healthTextSize.x + ImGui::CalcTextSize(" ").x;
                    float iconY = healthY + 5 * scaleGlobal;
                    
                    EspOutlinedText(draw_list, currentFontSize, ImVec2(textX, healthY), outlineColor, GatyoU32(healthColor), healthText.c_str());
                    
                    ImVec2 iconPos = ImVec2(iconX, iconY);
                    if (player.hurtTime >= 8) {
                        draw_list->AddImage((void*)(intptr_t)heart_blink_icon, iconPos, ImVec2(iconPos.x + iconSize, iconPos.y + iconSize));
                    } else {
                        draw_list->AddImage((void*)(intptr_t)heart_icon, iconPos, ImVec2(iconPos.x + iconSize, iconPos.y + iconSize));
                    }
                }
                
                if (espPlatform) {
                    GLint platformIcon = 0;
                    
                    if (player.platform == 1) platformIcon = android_icon;
                    else if (player.platform == 2) platformIcon = ios_icon;
                    else if (player.platform == 3) platformIcon = macos_icon;
                    else if (player.platform == 7 || player.platform == 8) platformIcon = windows_icon;
                    else if (player.platform == 11) platformIcon = ps_icon;
                    else if (player.platform == 12) platformIcon = nx_icon;
                    else if (player.platform == 13) platformIcon = xbox_icon;
                    else if (player.platform == 15) platformIcon = linux_icon;
                    
                    if (platformIcon != 0) {
                        float iconSize = currentFontSize;
                        float iconX = screenTop.x - (iconSize / 2.0f);
                        
                        ImVec2 iconPos = ImVec2(iconX, platformY);
                        draw_list->AddImage((void*)(intptr_t)platformIcon, iconPos, ImVec2(iconPos.x + iconSize, iconPos.y + iconSize));
                    }
                }
				
				if (espNametag) {
                    std::vector<ColoredText> coloredText = convertMinecraftColorsToImGui(player.nameTag);
                    // totems usados desde su ultima muerte, al final del nombre
                    std::string popsText = espPops && player.pops > 0 ? " " + TF(S_TargetPops, player.pops) : "";

                    float totalTextWidth = 0.0f;
                    for (const auto& ct : coloredText) {
                        float width = ImGui::CalcTextSize(ct.text.c_str()).x;
                        totalTextWidth += width;
                     }
                    totalTextWidth += ImGui::CalcTextSize(popsText.c_str()).x;

                     float centerX = screenTop.x;
                     float startX = centerX - (totalTextWidth / 2.0f);
                     float nameCurrentX = startX;

                     for (const auto& ct : coloredText) {
                         ImVec2 textSize = ImGui::CalcTextSize(ct.text.c_str());
                         ImVec2 nameOutlinePos = ImVec2(nameCurrentX, nametagY);

                         draw_list->AddText(nullptr, currentFontSize, ImVec2(nameOutlinePos.x -1, nameOutlinePos.y -1), outlineColor, ct.text.c_str());
                         draw_list->AddText(nullptr, currentFontSize, ImVec2(nameOutlinePos.x +1, nameOutlinePos.y +1), outlineColor, ct.text.c_str());
                         draw_list->AddText(nullptr, currentFontSize, ImVec2(nameOutlinePos.x -1, nameOutlinePos.y +1), outlineColor, ct.text.c_str());
                         draw_list->AddText(nullptr, currentFontSize, ImVec2(nameOutlinePos.x +1, nameOutlinePos.y -1), outlineColor, ct.text.c_str());

                         ImVec4 nameColor = ct.color;
                         nameColor.w *= opacity;
                         if (ct.bold) {
                             draw_list->AddText(ImVec2(nameCurrentX + 0.5f, nametagY), GatyoU32(nameColor), ct.text.c_str());
                             draw_list->AddText(ImVec2(nameCurrentX - 0.5f, nametagY), GatyoU32(nameColor), ct.text.c_str());
                         } else {
                             draw_list->AddText(ImVec2(nameCurrentX, nametagY), GatyoU32(nameColor), ct.text.c_str());
                         }
                         nameCurrentX += textSize.x;
                     }
                     if (!popsText.empty()) {
                         ImVec4 popsColor = GatyoState::Warning;
                         popsColor.w = opacity;
                         EspOutlinedText(draw_list, currentFontSize, ImVec2(nameCurrentX, nametagY), outlineColor, GatyoU32(popsColor), popsText.c_str());
                     }
                }
            }

            if (bottomVisible) {
                if (espLine) {
                    ImVec2 tracerStart = screenCenter;
                    if (espLineMode == 1) tracerStart = ImVec2(displaySize.x / 2, displaySize.y);
                    if (espLineMode == 2) tracerStart = ImVec2(displaySize.x / 2, 0);
                    ImVec2 tracerEnd(screenBottom.x, screenBottom.y);
                    float lineThickness = tracerThickness * scaleGlobal * distanceFactor;
                    draw_list->AddLine(tracerEnd, tracerStart, outlineColor, lineThickness + 3.0f * scaleGlobal);
                    if (tracerGradient) {
                        GatyoGradientLine(draw_list, tracerStart, tracerEnd, GatyoAlpha(palette.secondary, opacity * 0.35f), colorVec, lineThickness);
                    } else {
                        draw_list->AddLine(tracerEnd, tracerStart, currentColor, lineThickness);
                    }
                }
                
                if (espDistance) {
                    std::string distanceText = std::to_string(static_cast<int>(distance)) + "m";

                    ImVec2 textSize = ImGui::CalcTextSize(distanceText.c_str());
                    float textX = screenBottom.x - (textSize.x / 2.0f);
                    float textY = screenBottom.y + 10 * scaleGlobal;

                    EspOutlinedText(draw_list, currentFontSize, ImVec2(textX, textY), outlineColor, currentColor, distanceText.c_str());
                }
            }
        }
    }
}

void RenderDeathPosition(ImDrawList* draw_list, vec3_t cameraPos, glm::vec2 axisFov, glm::mat4 viewMatrix) {
    glm::vec2 displaySize = glm::vec2(screenWidth, screenHeight);
    glm::vec3 camPos = glm::vec3(cameraPos.x, cameraPos.y, cameraPos.z);

    static GLint death_icon = 0;
    if (!death_icon) death_icon = CreateTextureFromMemoryPNG(const_cast<std::uint8_t*>(DeathIcon), sizeof(DeathIcon));

    if (playerDeathPosX != 0 && playerDeathPosY != 0 && playerDeathPosZ != 0) {
        glm::vec3 deathPosition = glm::vec3(playerDeathPosX, playerDeathPosY, playerDeathPosZ);
        glm::vec2 screenPos;

        if (OWorldToScreen(camPos, deathPosition, screenPos, axisFov, displaySize, viewMatrix)) {
            vec3_t deathPos_t;
            deathPos_t.x = playerDeathPosX;
            deathPos_t.y = playerDeathPosY;
            deathPos_t.z = playerDeathPosZ;

            float distance = distanceTo(&cameraPos, &deathPos_t);
            std::string distanceText = std::to_string(static_cast<int>(distance)) + "m";

            ImVec2 iconSize = ImVec2(32 * scaleGlobal, 32 * scaleGlobal);

            ImVec2 iconPos = ImVec2(screenPos.x - iconSize.x / 2, screenPos.y - iconSize.y / 2);

            ImVec2 textSize = ImGui::CalcTextSize(distanceText.c_str());
            ImVec2 textPos = ImVec2(screenPos.x - textSize.x / 2, screenPos.y - iconSize.y / 2 - textSize.y - 2);

            float outline_thickness = 1.5 * scaleGlobal;
            ImU32 outline_color = GatyoU32(GatyoState::Shadow);

            for (int x = -1; x <= 1; x++) {
                for (int y = -1; y <= 1; y++) {
                    if (x == 0 && y == 0) continue;
                    ImVec2 offset_text_pos = ImVec2(textPos.x + x * outline_thickness, textPos.y + y * outline_thickness);
                    draw_list->AddText(offset_text_pos, outline_color, distanceText.c_str());
                }
            }

            draw_list->AddText(textPos, GatyoU32(GatyoGetPalette().text), distanceText.c_str());

            draw_list->AddImage((ImTextureID)death_icon, iconPos, ImVec2(iconPos.x + iconSize.x, iconPos.y + iconSize.y));
        }
    }
}

// Contorno de los minerales: solo las aristas exteriores de cada grupo de
// bloques iguales. Las aristas se recortan contra la camara, asi un bloque a
// medias detras de ti sigue mostrando la parte visible.
static inline uint64_t OreKey(int x, int y, int z) {
    return ((uint64_t)(uint32_t)(x & 0x3FFFFF) << 42) | ((uint64_t)(uint32_t)(y & 0xFFFFF) << 22) | (uint64_t)(uint32_t)(z & 0x3FFFFF);
}

void RenderOreESP(ImDrawList* draw_list, vec3_t cameraPos, glm::vec2 axisFov, glm::mat4 viewMatrix) {
    // conjunto de posiciones para buscar vecinos sin recorrer toda la lista
    std::unordered_set<uint64_t> occupied;
    occupied.reserve(g_world.ores.size() * 2);
    for (const XrayOres& ore : g_world.ores) occupied.insert(OreKey(ore.orePos.x, ore.orePos.y, ore.orePos.z));
    float thickness = 1.5f * scaleGlobal;

    for (XrayOres &ore : g_world.ores) {
        glm::vec3 basePos = glm::vec3(ore.orePosFloat.x, ore.orePosFloat.y, ore.orePosFloat.z);
        glm::vec3 corners[8];
        GatyoBoxCorners(basePos, basePos + glm::vec3(1.0f), corners);
        auto edge = [&](int a, int b) {
            GatyoLine3D(draw_list, g_view, corners[a], corners[b], ore.oreColor, thickness);
        };

        vec3_ti pos = ore.orePos;

        auto hasBlockAt = [&](int x, int y, int z) -> bool {
            return occupied.count(OreKey(x, y, z)) != 0;
        };

        bool hasLeft = hasBlockAt(pos.x-1, pos.y, pos.z);
        bool hasRight = hasBlockAt(pos.x+1, pos.y, pos.z);
        bool hasBottom = hasBlockAt(pos.x, pos.y-1, pos.z);
        bool hasTop = hasBlockAt(pos.x, pos.y+1, pos.z);
        bool hasFront = hasBlockAt(pos.x, pos.y, pos.z-1);
        bool hasBack = hasBlockAt(pos.x, pos.y, pos.z+1);

        bool hasBottomLeft = hasBlockAt(pos.x-1, pos.y-1, pos.z);
        bool hasBottomRight = hasBlockAt(pos.x+1, pos.y-1, pos.z);
        bool hasBottomFront = hasBlockAt(pos.x, pos.y-1, pos.z-1);
        bool hasBottomBack = hasBlockAt(pos.x, pos.y-1, pos.z+1);
        
        bool hasTopLeft = hasBlockAt(pos.x-1, pos.y+1, pos.z);
        bool hasTopRight = hasBlockAt(pos.x+1, pos.y+1, pos.z);
        bool hasTopFront = hasBlockAt(pos.x, pos.y+1, pos.z-1);
        bool hasTopBack = hasBlockAt(pos.x, pos.y+1, pos.z+1);
        
        bool hasLeftFront = hasBlockAt(pos.x-1, pos.y, pos.z-1);
        bool hasLeftBack = hasBlockAt(pos.x-1, pos.y, pos.z+1);
        bool hasRightFront = hasBlockAt(pos.x+1, pos.y, pos.z-1);
        bool hasRightBack = hasBlockAt(pos.x+1, pos.y, pos.z+1);

        if (!hasLeft) {
            if (!hasBottom && !hasBottomLeft) 
                edge(0, 3);
            if (!hasTop && !hasTopLeft)
                edge(4, 7);
            if (!hasFront && !hasLeftFront)
                edge(0, 4);
            if (!hasBack && !hasLeftBack)
                edge(3, 7);
        }

        if (!hasRight) {
            if (!hasBottom && !hasBottomRight)
                edge(1, 2);
            if (!hasTop && !hasTopRight)
                edge(5, 6);
            if (!hasFront && !hasRightFront)
                edge(1, 5);
            if (!hasBack && !hasRightBack)
                edge(2, 6);
        }

        if (!hasBottom) {
            if (!hasFront && !hasBottomFront)
                edge(0, 1);
            if (!hasRight && !hasBottomRight)
                edge(1, 2);
            if (!hasBack && !hasBottomBack)
                edge(2, 3);
            if (!hasLeft && !hasBottomLeft)
                edge(3, 0);
        }

        if (!hasTop) {
            if (!hasFront && !hasTopFront)
                edge(4, 5);
            if (!hasRight && !hasTopRight)
                edge(5, 6);
            if (!hasBack && !hasTopBack)
                edge(6, 7);
            if (!hasLeft && !hasTopLeft)
                edge(7, 4);
        }

        if (!hasFront) {
            if (!hasBottom && !hasBottomFront)
                edge(0, 1);
            if (!hasTop && !hasTopFront)
                edge(4, 5);
            if (!hasLeft && !hasLeftFront)
                edge(0, 4);
            if (!hasRight && !hasRightFront)
                edge(1, 5);
        }

        if (!hasBack) {
            if (!hasBottom && !hasBottomBack)
                edge(2, 3);
            if (!hasTop && !hasTopBack)
                edge(6, 7);
            if (!hasRight && !hasRightBack)
                edge(2, 6);
            if (!hasLeft && !hasLeftBack)
                edge(3, 7);
        }
    }
}
