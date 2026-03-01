// ThomsonParabola.cc
#include <TFile.h>
#include <TTreeReader.h>
#include <TTreeReaderValue.h>
#include <QApplication>
#include <QtDataVisualization/Q3DSurface>
#include <QtDataVisualization/QSurface3DSeries>
#include <QtDataVisualization/QSurfaceDataProxy>
#include <QLinearGradient>
#include <QVector3D>
#include <QWidget>
#include <vector>
#include <algorithm>
#include <iostream>
#include <cmath>

using namespace QtDataVisualization;

// --- Parameters ---
constexpr float BIN_SIZE = 1.0f; // 1 mm bins
constexpr float ENERGY_MIN = 2.0f;  // MeV
constexpr float ENERGY_MAX = 40.0f; // MeV

// Helper: Map energy to normalized [0,1] for color mapping
float normalizeEnergy(float energy) {
    return std::clamp((energy - ENERGY_MIN) / (ENERGY_MAX - ENERGY_MIN), 0.0f, 1.0f);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: ThomsonParabola <input.root> <tree_name>\n";
        return 1;
    }
    const char* filename = argv[1];
    const char* treename = argv[2];

    // --- 1. Read ROOT file and collect data range ---
    TFile* file = TFile::Open(filename);
    if (!file || file->IsZombie()) {
        std::cerr << "Error opening file: " << filename << "\n";
        return 1;
    }
    TTreeReader reader(treename, file);
    TTreeReaderValue<float> x(reader, "x");
    TTreeReaderValue<float> y(reader, "y");
    TTreeReaderValue<float> energy(reader, "energy");

    std::vector<float> x_vals, y_vals, e_vals;
    float x_min = 1e9, x_max = -1e9, y_min = 1e9, y_max = -1e9;
    while (reader.Next()) {
        x_vals.push_back(*x);
        y_vals.push_back(*y);
        e_vals.push_back(*energy);
        if (*x < x_min) x_min = *x;
        if (*x > x_max) x_max = *x;
        if (*y < y_min) y_min = *y;
        if (*y > y_max) y_max = *y;
    }
    file->Close();
    delete file;

    if (x_vals.empty()) {
        std::cerr << "No data found in tree.\n";
        return 1;
    }

    // --- 2. Bin data in 1mm x 1mm grid ---
    int n_xbins = static_cast<int>(std::ceil((x_max - x_min) / BIN_SIZE)) + 1;
    int n_ybins = static_cast<int>(std::ceil((y_max - y_min) / BIN_SIZE)) + 1;

    // Each bin stores: count, sum_energy (for mean), max_energy (for color mapping)
    struct Bin {
        int count = 0;
        float sum_energy = 0.0f;
        float max_energy = 0.0f;
    };
    std::vector<std::vector<Bin>> bins(n_xbins, std::vector<Bin>(n_ybins));

    for (size_t i = 0; i < x_vals.size(); ++i) {
        int ix = static_cast<int>(std::floor((x_vals[i] - x_min) / BIN_SIZE));
        int iy = static_cast<int>(std::floor((y_vals[i] - y_min) / BIN_SIZE));
        if (ix >= 0 && ix < n_xbins && iy >= 0 && iy < n_ybins) {
            Bin& bin = bins[ix][iy];
            bin.count += 1;
            bin.sum_energy += e_vals[i];
            if (e_vals[i] > bin.max_energy) bin.max_energy = e_vals[i];
        }
    }

    // --- 3. Qt5 3D Visualization ---
    QApplication app(argc, argv);
    Q3DSurface *graph = new Q3DSurface();
    QWidget *container = QWidget::createWindowContainer(graph);
    container->setMinimumSize(800, 600);
    container->setWindowTitle("Thomson Parabola 3D Surface");

    // Prepare data array for Q3DSurface
    QSurfaceDataArray *dataArray = new QSurfaceDataArray;
    dataArray->reserve(n_xbins);
    for (int ix = 0; ix < n_xbins; ++ix) {
        QSurfaceDataRow *row = new QSurfaceDataRow(n_ybins);
        float x_center = x_min + ix * BIN_SIZE + BIN_SIZE / 2.0f;
        for (int iy = 0; iy < n_ybins; ++iy) {
            float y_center = y_min + iy * BIN_SIZE + BIN_SIZE / 2.0f;
            const Bin& bin = bins[ix][iy];
            float z = (bin.count > 0) ? bin.count : 0.0f; // Height: count
            // Store energy in the "y" value for color mapping (Qt uses y as height)
            (*row)[iy].setPosition(QVector3D(x_center, z, y_center));
        }
        *dataArray << row;
    }

    QSurfaceDataProxy *proxy = new QSurfaceDataProxy();
    proxy->resetArray(dataArray);
    QSurface3DSeries *series = new QSurface3DSeries(proxy);

    // --- 4. Color Palette: Map energy to color gradient ---
    // We'll use a linear gradient from blue (low) to red (high)
    QLinearGradient gradient;
    gradient.setColorAt(0.0, Qt::blue);   // 2 MeV
    gradient.setColorAt(0.5, Qt::green);  // ~21 MeV
    gradient.setColorAt(1.0, Qt::red);    // 40 MeV
    series->setBaseGradient(gradient);
    series->setColorStyle(Q3DTheme::ColorStyleRangeGradient);

    // --- 5. Finalize and show ---
    graph->addSeries(series);
    graph->axisX()->setTitle("X [mm]");
    graph->axisZ()->setTitle("Y [mm]");
    graph->axisY()->setTitle("Counts");
    graph->axisX()->setRange(x_min, x_max);
    graph->axisZ()->setRange(y_min, y_max);

    container->show();
    return app.exec();
}


