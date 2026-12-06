#include "Image.hpp"
#include "Graph.hpp"
#include "IFT.hpp"
#include "SeedGenerator.hpp"
#include "SegmentationUtils.hpp"

#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

// Segmenta uma imagem com a IFT e salva o resultado em data/output/ift/<tipo>/
// name: nome da imagem (ex: "frutas")
// type: pasta de entrada, "colored" ou "grayscale"
void segmentImage(
    const std::string& name,
    const std::string& type,
    int numSeeds,
    PathCost pathCost
) {
    std::string costName = (pathCost == PathCost::Max) ? "max" : "sum";

    // 1. Carregar a imagem e montar o grafo (vizinhança 8, igual aos outros métodos)
    Image image("../data/input/" + type + "/" + name + ".png");
    Graph graph(image, Neighborhood::Eight);

    // 2. Gerar as sementes em grade
    std::vector<Seed> seeds = generateGridSeeds(
        graph.getWidth(),
        graph.getHeight(),
        numSeeds
    );

    // 3. Rodar a IFT
    IFT ift;
    std::vector<int> labels = ift.segment(graph, seeds, pathCost);

    // 4. Contar os segmentos (cada semente gera uma região)
    int segmentCount = *std::max_element(labels.begin(), labels.end()) + 1;

    // 5. Colorir as regiões e desenhar as fronteiras sobre a imagem original
    Image segmented = SegmentationUtils::colorizeLabels(
        labels,
        graph.getWidth(),
        graph.getHeight()
    );
    Image boundaries = SegmentationUtils::drawBoundaries(
        image,
        labels,
        Neighborhood::Eight
    );

    // 6. Salvar (as pastas data/output/ift/colored e grayscale precisam existir)
    std::string base = "../data/output/ift/" + type + "/" + name + "_" + std::to_string(seeds.size())
                     + "seeds_" + costName;

    segmented.save(base + ".png");
    boundaries.save(base + "_boundaries.png");

    std::cout << "=== IFT " << name << " (" << type << ") ===\n";
    std::cout << "Funcao de custo: f_" << costName << '\n';
    std::cout << "Vertices: " << graph.getVertexCount() << '\n';
    std::cout << "Sementes: " << seeds.size() << '\n';
    std::cout << "Segmentos encontrados: " << segmentCount << '\n';
    std::cout << "Imagem salva em " << base << ".png\n\n";
}

int main() {

    try {
        // Parâmetros do experimento: mude aqui para testar outros valores
        std::string name = "frutas";
        int numSeeds = 300;

        // A mesma imagem, colorida e em tons de cinza, com as duas funções de custo
        segmentImage(name, "colored", numSeeds, PathCost::Max);
        segmentImage(name, "colored", numSeeds, PathCost::Sum);
        segmentImage(name, "grayscale", numSeeds, PathCost::Max);
        segmentImage(name, "grayscale", numSeeds, PathCost::Sum);

    } catch (const std::exception& e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return 1;
    }

    return 0;
} 