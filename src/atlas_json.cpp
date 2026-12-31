#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "atlas_internal.hpp"

namespace ris_atlas_packer_internal {

namespace {

void AppendEscaped(std::string& out, const std::string& value) {
  out.push_back('"');
  for (char ch : value) {
    switch (ch) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        if (static_cast<unsigned char>(ch) < 0x20) {
          char buffer[8];
          std::snprintf(buffer, sizeof(buffer), "\\u%04x", static_cast<unsigned char>(ch));
          out += buffer;
        } else {
          out.push_back(ch);
        }
        break;
    }
  }
  out.push_back('"');
}

void AppendIndent(std::string& out, int depth) {
  out.append(static_cast<size_t>(depth) * 2, ' ');
}

struct JsonParser {
  const std::string& text;
  size_t pos = 0;
  bool failed = false;

  void SkipWs() {
    while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) {
      ++pos;
    }
  }

  bool Consume(char expected) {
    SkipWs();
    if (pos >= text.size() || text[pos] != expected) {
      failed = true;
      return false;
    }
    ++pos;
    return true;
  }

  bool ParseString(std::string& out) {
    SkipWs();
    if (pos >= text.size() || text[pos] != '"') {
      failed = true;
      return false;
    }
    ++pos;
    out.clear();
    while (pos < text.size()) {
      const char ch = text[pos++];
      if (ch == '"') {
        return true;
      }
      if (ch == '\\') {
        if (pos >= text.size()) {
          failed = true;
          return false;
        }
        const char esc = text[pos++];
        switch (esc) {
          case '"':
          case '\\':
          case '/':
            out.push_back(esc);
            break;
          case 'n':
            out.push_back('\n');
            break;
          case 'r':
            out.push_back('\r');
            break;
          case 't':
            out.push_back('\t');
            break;
          case 'u': {
            if (pos + 4 > text.size()) {
              failed = true;
              return false;
            }
            unsigned code = 0;
            for (int i = 0; i < 4; ++i) {
              const char hex = text[pos++];
              code <<= 4;
              if (hex >= '0' && hex <= '9') {
                code |= static_cast<unsigned>(hex - '0');
              } else if (hex >= 'a' && hex <= 'f') {
                code |= static_cast<unsigned>(hex - 'a' + 10);
              } else if (hex >= 'A' && hex <= 'F') {
                code |= static_cast<unsigned>(hex - 'A' + 10);
              } else {
                failed = true;
                return false;
              }
            }
            if (code < 0x80) {
              out.push_back(static_cast<char>(code));
            } else {
              // Names in this format are file stems; keep non-ASCII as UTF-8 replacement-safe bytes
              // only for the BMP. Encode as UTF-8.
              if (code < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
              } else {
                out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
              }
            }
            break;
          }
          default:
            failed = true;
            return false;
        }
      } else {
        out.push_back(ch);
      }
    }
    failed = true;
    return false;
  }

  bool ParseNumber(double& out) {
    SkipWs();
    const size_t start = pos;
    if (pos < text.size() && (text[pos] == '-' || text[pos] == '+')) {
      ++pos;
    }
    bool any = false;
    while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) {
      any = true;
      ++pos;
    }
    if (pos < text.size() && text[pos] == '.') {
      ++pos;
      while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) {
        any = true;
        ++pos;
      }
    }
    if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
      ++pos;
      if (pos < text.size() && (text[pos] == '-' || text[pos] == '+')) {
        ++pos;
      }
      while (pos < text.size() && std::isdigit(static_cast<unsigned char>(text[pos]))) {
        ++pos;
      }
    }
    if (!any) {
      failed = true;
      return false;
    }
    out = std::strtod(text.c_str() + start, nullptr);
    return true;
  }

  bool ParseBool(bool& out) {
    SkipWs();
    if (text.compare(pos, 4, "true") == 0) {
      pos += 4;
      out = true;
      return true;
    }
    if (text.compare(pos, 5, "false") == 0) {
      pos += 5;
      out = false;
      return true;
    }
    failed = true;
    return false;
  }

  bool SkipValue() {
    SkipWs();
    if (pos >= text.size()) {
      failed = true;
      return false;
    }
    const char ch = text[pos];
    if (ch == '"') {
      std::string ignored;
      return ParseString(ignored);
    }
    if (ch == '{') {
      return SkipObject();
    }
    if (ch == '[') {
      return SkipArray();
    }
    if (ch == 't' || ch == 'f') {
      bool ignored = false;
      return ParseBool(ignored);
    }
    if (text.compare(pos, 4, "null") == 0) {
      pos += 4;
      return true;
    }
    double ignored = 0;
    return ParseNumber(ignored);
  }

  bool SkipObject() {
    if (!Consume('{')) {
      return false;
    }
    SkipWs();
    if (pos < text.size() && text[pos] == '}') {
      ++pos;
      return true;
    }
    while (!failed) {
      std::string key;
      if (!ParseString(key) || !Consume(':') || !SkipValue()) {
        return false;
      }
      SkipWs();
      if (pos < text.size() && text[pos] == ',') {
        ++pos;
        continue;
      }
      return Consume('}');
    }
    return false;
  }

  bool SkipArray() {
    if (!Consume('[')) {
      return false;
    }
    SkipWs();
    if (pos < text.size() && text[pos] == ']') {
      ++pos;
      return true;
    }
    while (!failed) {
      if (!SkipValue()) {
        return false;
      }
      SkipWs();
      if (pos < text.size() && text[pos] == ',') {
        ++pos;
        continue;
      }
      return Consume(']');
    }
    return false;
  }
};

bool ParseRect(JsonParser& parser, ris_atlas_packer_rect& rect) {
  if (!parser.Consume('{')) {
    return false;
  }
  bool have_x = false;
  bool have_y = false;
  bool have_w = false;
  bool have_h = false;
  parser.SkipWs();
  if (parser.pos < parser.text.size() && parser.text[parser.pos] == '}') {
    ++parser.pos;
    return false;
  }
  while (!parser.failed) {
    std::string key;
    if (!parser.ParseString(key) || !parser.Consume(':')) {
      return false;
    }
    double number = 0;
    if (key == "x" || key == "y" || key == "width" || key == "height") {
      if (!parser.ParseNumber(number)) {
        return false;
      }
      const int32_t value = static_cast<int32_t>(number);
      if (key == "x") {
        rect.x = value;
        have_x = true;
      } else if (key == "y") {
        rect.y = value;
        have_y = true;
      } else if (key == "width") {
        rect.width = value;
        have_w = true;
      } else {
        rect.height = value;
        have_h = true;
      }
    } else if (!parser.SkipValue()) {
      return false;
    }
    parser.SkipWs();
    if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
      ++parser.pos;
      continue;
    }
    if (!parser.Consume('}')) {
      return false;
    }
    break;
  }
  return have_x && have_y && have_w && have_h && rect.width > 0 && rect.height > 0;
}

bool ParseSprite(JsonParser& parser, SpriteRecord& sprite) {
  if (!parser.Consume('{')) {
    return false;
  }
  bool have_name = false;
  bool have_file = false;
  bool have_rect = false;
  bool have_u0 = false;
  bool have_u1 = false;
  bool have_v0 = false;
  bool have_v1 = false;
  parser.SkipWs();
  while (!parser.failed) {
    std::string key;
    if (!parser.ParseString(key) || !parser.Consume(':')) {
      return false;
    }
    if (key == "name") {
      have_name = parser.ParseString(sprite.name);
    } else if (key == "file_name") {
      have_file = parser.ParseString(sprite.file_name);
    } else if (key == "source_rect") {
      have_rect = ParseRect(parser, sprite.source_rect);
    } else if (key == "u0" || key == "u1" || key == "v0" || key == "v1") {
      double number = 0;
      if (!parser.ParseNumber(number)) {
        return false;
      }
      const float value = static_cast<float>(number);
      if (key == "u0") {
        sprite.u0 = value;
        have_u0 = true;
      } else if (key == "u1") {
        sprite.u1 = value;
        have_u1 = true;
      } else if (key == "v0") {
        sprite.v0 = value;
        have_v0 = true;
      } else {
        sprite.v1 = value;
        have_v1 = true;
      }
    } else if (key == "rotated" || key == "trimmed") {
      bool flag = false;
      if (!parser.ParseBool(flag)) {
        return false;
      }
      if (key == "rotated") {
        sprite.rotated = flag;
      } else {
        sprite.trimmed = flag;
      }
    } else if (key == "original_width" || key == "original_height" || key == "trim_offset_x" ||
               key == "trim_offset_y") {
      double number = 0;
      if (!parser.ParseNumber(number)) {
        return false;
      }
      const int32_t value = static_cast<int32_t>(number);
      if (key == "original_width") {
        sprite.original_width = value;
      } else if (key == "original_height") {
        sprite.original_height = value;
      } else if (key == "trim_offset_x") {
        sprite.trim_offset_x = value;
      } else {
        sprite.trim_offset_y = value;
      }
    } else if (!parser.SkipValue()) {
      return false;
    }
    if (parser.failed) {
      return false;
    }
    parser.SkipWs();
    if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
      ++parser.pos;
      continue;
    }
    if (!parser.Consume('}')) {
      return false;
    }
    break;
  }
  if (!have_name || !have_file || !have_rect || !have_u0 || !have_u1 || !have_v0 || !have_v1) {
    return false;
  }
  if (sprite.original_width <= 0) {
    sprite.original_width = sprite.rotated ? sprite.source_rect.height : sprite.source_rect.width;
  }
  if (sprite.original_height <= 0) {
    sprite.original_height = sprite.rotated ? sprite.source_rect.width : sprite.source_rect.height;
  }
  return true;
}

bool ParsePage(JsonParser& parser, PageRecord& page, std::vector<SpriteRecord>& sprites,
               int32_t page_index) {
  if (!parser.Consume('{')) {
    return false;
  }
  bool have_name = false;
  bool have_file = false;
  parser.SkipWs();
  while (!parser.failed) {
    std::string key;
    if (!parser.ParseString(key) || !parser.Consume(':')) {
      return false;
    }
    if (key == "name") {
      have_name = parser.ParseString(page.name);
    } else if (key == "file_name") {
      have_file = parser.ParseString(page.file_name);
    } else if (key == "file_path") {
      if (!parser.ParseString(page.file_path)) {
        return false;
      }
    } else if (key == "padding") {
      double number = 0;
      if (!parser.ParseNumber(number)) {
        return false;
      }
      page.padding = static_cast<int32_t>(number);
    } else if (key == "format") {
      if (!parser.ParseString(page.format)) {
        return false;
      }
    } else if (key == "width" || key == "height") {
      double number = 0;
      if (!parser.ParseNumber(number)) {
        return false;
      }
      if (key == "width") {
        page.width = static_cast<int32_t>(number);
      } else {
        page.height = static_cast<int32_t>(number);
      }
    } else if (key == "sprites") {
      if (!parser.Consume('[')) {
        return false;
      }
      parser.SkipWs();
      if (parser.pos < parser.text.size() && parser.text[parser.pos] == ']') {
        ++parser.pos;
      } else {
        while (!parser.failed) {
          SpriteRecord sprite;
          if (!ParseSprite(parser, sprite)) {
            return false;
          }
          sprite.page_name = page.name;
          sprite.page_index = page_index;
          sprites.push_back(sprite);
          ++page.sprite_count;
          parser.SkipWs();
          if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
            ++parser.pos;
            continue;
          }
          if (!parser.Consume(']')) {
            return false;
          }
          break;
        }
      }
    } else if (!parser.SkipValue()) {
      return false;
    }
    if (parser.failed) {
      return false;
    }
    parser.SkipWs();
    if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
      ++parser.pos;
      continue;
    }
    if (!parser.Consume('}')) {
      return false;
    }
    break;
  }
  if (page.file_path.empty() && !page.file_name.empty()) {
    page.file_path = page.file_name;
    if (page.file_path.size() < 4 || page.file_path.substr(page.file_path.size() - 4) != ".png") {
      page.file_path += ".png";
    }
  }
  if (page.format.empty()) {
    page.format = "PNG";
  }
  return have_name && have_file;
}

}  // namespace

ris_atlas_packer_error WriteAtlasJson(const char* path, const std::vector<PageRecord>& pages,
                                      const std::vector<SpriteRecord>& sprites) {
  std::string out;
  out += "{\n";
  out += "  \"version\": \"0.1.0\",\n";
  out += "  \"app\": \"ris-atlas-packer\",\n";
  out += "  \"sprite_sheets\": [\n";
  for (size_t page_index = 0; page_index < pages.size(); ++page_index) {
    const PageRecord& page = pages[page_index];
    AppendIndent(out, 2);
    out += "{\n";
    AppendIndent(out, 3);
    out += "\"name\": ";
    AppendEscaped(out, page.name);
    out += ",\n";
    AppendIndent(out, 3);
    out += "\"file_name\": ";
    AppendEscaped(out, page.file_name);
    out += ",\n";
    AppendIndent(out, 3);
    out += "\"file_path\": ";
    AppendEscaped(out, page.file_path);
    out += ",\n";
    AppendIndent(out, 3);
    out += "\"padding\": " + std::to_string(page.padding) + ",\n";
    AppendIndent(out, 3);
    out += "\"format\": ";
    AppendEscaped(out, page.format);
    out += ",\n";
    AppendIndent(out, 3);
    out += "\"width\": " + std::to_string(page.width) + ",\n";
    AppendIndent(out, 3);
    out += "\"height\": " + std::to_string(page.height) + ",\n";
    AppendIndent(out, 3);
    out += "\"sprites\": [\n";

    bool first = true;
    for (const SpriteRecord& sprite : sprites) {
      if (sprite.page_index != static_cast<int32_t>(page_index)) {
        continue;
      }
      if (!first) {
        out += ",\n";
      }
      first = false;
      AppendIndent(out, 4);
      out += "{\n";
      AppendIndent(out, 5);
      out += "\"name\": ";
      AppendEscaped(out, sprite.name);
      out += ",\n";
      AppendIndent(out, 5);
      out += "\"file_name\": ";
      AppendEscaped(out, sprite.file_name);
      out += ",\n";
      AppendIndent(out, 5);
      out += "\"source_rect\": { \"x\": " + std::to_string(sprite.source_rect.x) +
             ", \"y\": " + std::to_string(sprite.source_rect.y) +
             ", \"width\": " + std::to_string(sprite.source_rect.width) +
             ", \"height\": " + std::to_string(sprite.source_rect.height) + " },\n";
      AppendIndent(out, 5);
      {
        std::ostringstream uv;
        uv.setf(std::ios::fixed);
        uv.precision(8);
        uv << "\"u0\": " << sprite.u0 << ",\n";
        AppendIndent(out, 5);
        out += uv.str();
        uv.str("");
        uv << "\"u1\": " << sprite.u1 << ",\n";
        AppendIndent(out, 5);
        out += uv.str();
        uv.str("");
        uv << "\"v0\": " << sprite.v0 << ",\n";
        AppendIndent(out, 5);
        out += uv.str();
        uv.str("");
        uv << "\"v1\": " << sprite.v1 << ",\n";
        AppendIndent(out, 5);
        out += uv.str();
      }
      AppendIndent(out, 5);
      out += std::string("\"rotated\": ") + (sprite.rotated ? "true" : "false") + ",\n";
      AppendIndent(out, 5);
      out += std::string("\"trimmed\": ") + (sprite.trimmed ? "true" : "false") + ",\n";
      AppendIndent(out, 5);
      out += "\"original_width\": " + std::to_string(sprite.original_width) + ",\n";
      AppendIndent(out, 5);
      out += "\"original_height\": " + std::to_string(sprite.original_height) + ",\n";
      AppendIndent(out, 5);
      out += "\"trim_offset_x\": " + std::to_string(sprite.trim_offset_x) + ",\n";
      AppendIndent(out, 5);
      out += "\"trim_offset_y\": " + std::to_string(sprite.trim_offset_y) + "\n";
      AppendIndent(out, 4);
      out += "}";
    }
    out += "\n";
    AppendIndent(out, 3);
    out += "]\n";
    AppendIndent(out, 2);
    out += "}";
    if (page_index + 1 < pages.size()) {
      out += ",";
    }
    out += "\n";
  }
  out += "  ]\n";
  out += "}\n";

  std::ofstream file(path, std::ios::binary);
  if (!file) {
    return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
  }
  file.write(out.data(), static_cast<std::streamsize>(out.size()));
  if (!file) {
    return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
  }
  return RIS_ATLAS_PACKER_SUCCESS;
}

ris_atlas_packer_error ReadAtlasJson(const char* path, std::vector<PageRecord>& pages,
                                     std::vector<SpriteRecord>& sprites) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    std::ifstream probe(path);
    if (!probe) {
      return RIS_ATLAS_PACKER_FILE_NOT_FOUND;
    }
    return RIS_ATLAS_PACKER_FILE_OPEN_FAILED;
  }
  std::ostringstream buffer;
  buffer << input.rdbuf();
  const std::string text = buffer.str();

  JsonParser parser{text};
  if (!parser.Consume('{')) {
    return RIS_ATLAS_PACKER_PARSE_ERROR;
  }
  bool have_sheets = false;
  parser.SkipWs();
  while (!parser.failed) {
    std::string key;
    if (!parser.ParseString(key) || !parser.Consume(':')) {
      return RIS_ATLAS_PACKER_PARSE_ERROR;
    }
    if (key == "sprite_sheets") {
      if (!parser.Consume('[')) {
        return RIS_ATLAS_PACKER_PARSE_ERROR;
      }
      have_sheets = true;
      parser.SkipWs();
      if (parser.pos < parser.text.size() && parser.text[parser.pos] == ']') {
        ++parser.pos;
      } else {
        while (!parser.failed) {
          PageRecord page;
          const int32_t page_index = static_cast<int32_t>(pages.size());
          if (!ParsePage(parser, page, sprites, page_index)) {
            return RIS_ATLAS_PACKER_PARSE_ERROR;
          }
          // Page pixel size is not a RisSpriteToolkit field. Recover it from the sprite UVs
          // when width/height were omitted: page = rect_edge / uv, using the first sprite.
          if ((page.width <= 0 || page.height <= 0) && page.sprite_count > 0) {
            for (const SpriteRecord& sprite : sprites) {
              if (sprite.page_index != page_index) {
                continue;
              }
              if (page.width <= 0 && sprite.u1 > sprite.u0) {
                page.width = static_cast<int32_t>(std::lround(
                    static_cast<double>(sprite.source_rect.width) / (sprite.u1 - sprite.u0)));
              }
              if (page.height <= 0 && sprite.v1 > sprite.v0) {
                page.height = static_cast<int32_t>(std::lround(
                    static_cast<double>(sprite.source_rect.height) / (sprite.v1 - sprite.v0)));
              }
              break;
            }
          }
          pages.push_back(page);
          parser.SkipWs();
          if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
            ++parser.pos;
            continue;
          }
          if (!parser.Consume(']')) {
            return RIS_ATLAS_PACKER_PARSE_ERROR;
          }
          break;
        }
      }
    } else if (!parser.SkipValue()) {
      return RIS_ATLAS_PACKER_PARSE_ERROR;
    }
    parser.SkipWs();
    if (parser.pos < parser.text.size() && parser.text[parser.pos] == ',') {
      ++parser.pos;
      continue;
    }
    if (!parser.Consume('}')) {
      return RIS_ATLAS_PACKER_PARSE_ERROR;
    }
    break;
  }
  if (parser.failed || !have_sheets) {
    return RIS_ATLAS_PACKER_PARSE_ERROR;
  }
  for (PageRecord& page : pages) {
    std::string format = page.format;
    for (char& ch : format) {
      ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    if (format != "PNG") {
      return RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT;
    }
  }
  return RIS_ATLAS_PACKER_SUCCESS;
}

}  // namespace ris_atlas_packer_internal
