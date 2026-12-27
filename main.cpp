#include <drogon/drogon.h>
#include <stb_image.h>
#include <stb_image_write.h>
#include <fstream>
#include <sstream>
#include <vector>
#include "colorsim.h"

using namespace drogon;

HttpResponsePtr indexPage(const HttpRequestPtr& req) {
    std::ifstream file("templates/index.html");
    if (!file) return HttpResponse::newNotFoundResponse();
    std::stringstream buffer;
    buffer << file.rdbuf();
    auto resp = HttpResponse::newHttpResponse();
    resp->setContentTypeCode(CT_TEXT_HTML);
    resp->setBody(buffer.str());
    return resp;
}

HttpResponsePtr processImage(const HttpRequestPtr& req) {
    MultiPartParser parser;
    if (parser.parse(req) != 0) {
        return HttpResponse::newBadRequestResponse("Ошибка парсинга формы");
    }

    const auto& files = parser.getFiles();
    if (files.empty()) {
        return HttpResponse::newBadRequestResponse("Файл не загружен");
    }

    std::string typeStr = req->getParameter("type");
    VisionType type = VisionType::Normal;
    if (typeStr == "protan") type = VisionType::Protanopia;
    else if (typeStr == "deutan") type = VisionType::Deuteranopia;
    else if (typeStr == "tritan") type = VisionType::Tritanopia;

    const auto& file = files[0];
    const std::string& content = file.fileContent();

    int w, h, channels;
    unsigned char* data = stbi_load_from_memory(
        reinterpret_cast<const unsigned char*>(content.data()),
        static_cast<int>(content.size()),
        &w, &h, &channels, 3
    );

    if (!data) {
        return HttpResponse::newBadRequestResponse("Не удалось декодировать изображение");
    }

    simulateColorBlindness(data, w, h, type);

    int pngSize = 0;
    unsigned char* pngData = stbi_write_png_to_mem(
        data, w * 3, w, h, 3, &pngSize
    );

    stbi_image_free(data);

    if (!pngData) {
        return HttpResponse::newInternalServerErrorResponse("Ошибка кодирования PNG");
    }

    std::string result(reinterpret_cast<char*>(pngData), pngSize);
    free(pngData);

    auto resp = HttpResponse::newHttpResponse();
    resp->setContentTypeCode(CT_IMAGE_PNG);
    resp->setBody(result);
    return resp;
}

int main() {
    app().registerHandler("/", &indexPage);
    app().registerHandler("/process", &processImage, {Post});
    app().setDocumentRoot("./templates");
    app().addListener("0.0.0.0", 8080);
    app().run();
    return 0;
}