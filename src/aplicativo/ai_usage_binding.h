// Liga o uso de IA de uma ilha à fonte dos arquivos (AiUsageFiles): uma fonte para todas as ilhas
// (mod: a thread de olhar dos arquivos é uma só, da ilha principal, enquanto alguma ilha mostra o
// uso: UpdateAiUsageWatch, 101834). A fonte só lê enquanto alguma ilha tem a opção ligada, e o que
// leu chega a todas; copiar a linha da linha de status entra como `copy` (o aplicativo passa a área
// de transferência de verdade, os testes uma que só anota). Usado pelo aplicativo e pelos testes.
#pragma once

#include "fontes/ai_usage_files.h"
#include "modelo/island_model.h"

#include <QObject>

#include <functional>

inline void bindAiUsage(AiUsageFiles &source, IslandModel &model, std::function<bool(const QString &)> copy)
{
    AiUsageModel *usage = model.aiUsage();
    usage->setStatusFile(source.claudeFile());
    usage->setFilePreparer([&source] { return source.prepareClaudeFile(); });
    usage->setLineCopier(std::move(copy));
    QObject::connect(&source, &AiUsageFiles::read, usage, &AiUsageModel::setRead);
    // Quem mostra o valor pede a leitura; quem para de mostrar a solta.
    auto follow = [&source, usage] {
        if (usage->wanted())
            source.want(usage, usage->claudeOn());
        else
            source.release(usage);
    };
    QObject::connect(usage, &AiUsageModel::readingWantedChanged, usage, follow);
    follow();
}
