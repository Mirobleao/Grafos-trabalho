#include "Image.hpp"
#include "Graph.hpp"
#include "IFT.hpp"
#include "SeedGenerator.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <vector>

// Pinta cada região com a cor média dos seus pixels (mesma regra do relatório)
Image paintByMeanColor(
    const Image& image,
    const std::vector<int>& labels,
    int segmentCount
) {
    int width = image.width();
    int height = image.height();

    // Soma das cores (B, G, R) e quantidade de pixels de cada região
    std::vector<cv::Vec3d> sum(segmentCount, cv::Vec3d(0, 0, 0));
    std::vector<int> count(segmentCount, 0);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int label = labels[y * width + x];
            cv::Vec3b color = image.colorAt(x, y);

            sum[label] += cv::Vec3d(color[0], color[1], color[2]);
            count[label]++;
        }
    }

    // Cada pixel recebe a média da sua região
    cv::Mat painted(height, width, CV_8UC3);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int label = labels[y * width + x];
            cv::Vec3d mean = sum[label] / count[label];

            painted.at<cv::Vec3b>(y, x) = cv::Vec3b(
                cvRound(mean[0]),
                cvRound(mean[1]),
                cvRound(mean[2])
            );
        }
    }

    return Image(painted);
}

// Segmenta uma imagem com a IFT e salva o resultado em data/output/ift/<tipo>/
// name: nome da imagem (ex: "xicara")
// type: pasta de entrada, "colored" ou "grayscale"
void segmentImage(
    const std::string& name,
    const std::string& type,
    int numSeeds,
    PathCost pathCost
) {
    // 1. Carregar a imagem e montar o grafo (vizinhança 4, como no relatório)
    Image image("../data/input/" + type + "/" + name + ".png");
    Graph graph(image, Neighborhood::Four);

    // 2. Gerar as sementes em grade
    std::vector<Seed> seeds = generateGridSeeds(
        graph.getWidth(),
        graph.getHeight(),
        numSeeds
    );

    // 3. Rodar a IFT e medir o tempo
    IFT ift;

    auto start = std::chrono::steady_clock::now();
    std::vector<int> labels = ift.segment(graph, seeds, pathCost);
    auto end = std::chrono::steady_clock::now();

    double seconds = std::chrono::duration<double>(end - start).count();

    // 4. Cada semente gera uma região
    int segmentCount = seeds.size();

    // 5. Pintar as regiões pela cor média
    Image segmented = paintByMeanColor(image, labels, segmentCount);

    // 6. Salvar (as pastas data/output/ift/colored e grayscale precisam existir)
    std::string file = "../data/output/ift/" + type + "/" + name + "_"
                     + std::to_string(numSeeds) + "sementes.png";

    segmented.save(file);

    std::cout << "=== IFT " << name << " (" << type << ") ===\n";
    std::cout << "Sementes pedidas: " << numSeeds << '\n';
    std::cout << "Segmentos encontrados: " << segmentCount << '\n';
    std::cout << "Tempo da IFT: " << seconds << " s\n";
    std::cout << "Imagem salva em " << file << "\n\n";
}

int main() {

    try {
        // Parâmetros do experimento do relatório: mude aqui para testar outros
        std::string name = "xicara";
        PathCost pathCost = PathCost::Sum;

        // A mesma imagem, colorida e em tons de cinza, com 200 e 1000 sementes
        segmentImage(name, "colored", 200, pathCost);
        segmentImage(name, "colored", 1000, pathCost);
        segmentImage(name, "grayscale", 200, pathCost);
        segmentImage(name, "grayscale", 1000, pathCost);

    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return 1;
    }

    return 0;
}