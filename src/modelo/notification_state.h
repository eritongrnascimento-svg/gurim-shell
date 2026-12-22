// Uma notificação, em valores simples: o que a fonte de notificações informa e o modelo mostra.
#pragma once

#include <QString>

struct Notification {
    uint id = 0;          // o número que o serviço de notificações deu a ela
    QString appName;      // o nome do aplicativo que a enviou
    QString appIcon;      // o ícone que o aplicativo informa (nome do tema ou caminho), vazio sem ele
    QString desktopEntry; // o .desktop do aplicativo, sem a extensão, quando ele informa
    QString summary;
    QString body;         // em texto simples
    QString image;        // a foto de quem enviou: file:// ou data:, vazio sem foto
    // A foto de quem enviou na internet (https), só baixada com bannerWebPictures; baixada,
    // ela vai para `image` e esta fica vazia.
    QString webPicture;
    // O aplicativo pediu a foto redonda (a dica "hint-crop" = "circle", como o hint-crop do toast do
    // mod, 12410); sem o pedido, cantos de raio 8.
    bool imageCircle = false;
    // Só atualiza a que a ilha ainda tem (a foto baixada depois); nunca entra como nova.
    bool updateOnly = false;
    QString file;         // o arquivo de que ela fala (x-kde-urls), quando é local: file://
    bool hasDefault = false; // tem a ação padrão ("default"), que o clique executa
    // Uma chamada, um alarme ou outra crítica: vem primeiro, segura os outros avisos e passa
    // pelo "Não incomodar" (urgência 2, ou a categoria "call.incoming").
    bool urgent = false;
    // O som repete enquanto o aviso dela está na pílula, por um minuto no máximo (a chamada
    // chegando, categoria "call.incoming"; o mod: <audio loop>, ToastSoundLoops, 91336).
    bool loop = false;
    // Dá para responder no aviso (a ação "inline-reply"); só com a ilha cuidando das notificações.
    bool canReply = false;
    QString replyPlaceholder; // o texto do campo vazio, quando o aplicativo informa
    // O som: um arquivo (caminho ou file://), um nome do tema de sons, vazio para o de sempre,
    // ou "silent" para nenhum (o aplicativo pediu, ou toca o seu próprio).
    QString sound;
    bool operator==(const Notification &) const = default;
};
