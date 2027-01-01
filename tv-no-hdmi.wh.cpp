// ==WindhawkMod==
// @id              tv-hdmi
// @name            TV no HDMI (liga/desliga)
// @description     Botão na barra de tarefas: ON deixa a imagem só na TV, OFF volta aos monitores
// @version         1.3
// @author          Feito em casa
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -lgdi32 -lgdiplus -lshell32 -luser32 -ladvapi32
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# TV no HDMI

Um botão ao lado do relogio. Um clique alterna:

- **ON (verde)**: imagem só na TV, pelo HDMI. Os outros monitores apagam.
- **OFF (cinza)**: imagem nos outros monitores. A TV sai.

O atalho Ctrl+Alt+F12 faz o mesmo que o clique, e serve para voltar mesmo sem ver a tela.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- nomeTv: LG TV
  $name: Começo do nome da TV
  $description: Como o Windows chama a TV (Configurações > Tela > Exibição avançada)
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <shellapi.h>
#include <gdiplus.h>
#include <string>
#include <vector>

constexpr UINT WM_ICONE = WM_APP + 1, WM_SAIR = WM_APP + 2, UID_ICONE = 0x5456;
constexpr UINT T_PROCURA = 1, T_ESTADO = 2, T_FIXAR = 3;
constexpr WCHAR DICA[] = L"TV no HDMI";

struct Config {
    std::vector<DISPLAYCONFIG_PATH_INFO> p;
    std::vector<DISPLAYCONFIG_MODE_INFO> m;
};

std::wstring g_nomeTv = L"LG TV";
HANDLE g_thread;
HWND g_wnd;
UINT g_msgBarra, g_msgPedido;
bool g_temIcone, g_ligado;
bool g_quer;           // o usuario deixou em ON
bool g_saiu;           // a TV sumiu (desligada ou sem cabo) com o botao em ON
int g_voltas;          // quantas vezes ja voltou sozinho para a TV desde a ultima piscada de energia
ULONGLONG g_energia;   // quando a tomada caiu ou voltou
ULONGLONG g_fimTroca;

bool Ler(UINT32 quais, Config& c) {
    for (int i = 0; i < 5; i++) {
        UINT32 np, nm;
        if (GetDisplayConfigBufferSizes(quais, &np, &nm) != ERROR_SUCCESS) return false;
        c.p.resize(np);
        c.m.resize(nm);
        LONG r = QueryDisplayConfig(quais, &np, c.p.data(), &nm, c.m.data(), nullptr);
        if (r == ERROR_SUCCESS) {
            c.p.resize(np);
            c.m.resize(nm);
            return true;
        }
        if (r != ERROR_INSUFFICIENT_BUFFER) return false;
    }
    return false;
}

bool EhTv(const DISPLAYCONFIG_PATH_INFO& p) {
    DISPLAYCONFIG_TARGET_DEVICE_NAME n{};
    n.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME, sizeof(n), p.targetInfo.adapterId, p.targetInfo.id};
    if (DisplayConfigGetDeviceInfo(&n.header) != ERROR_SUCCESS) return false;
    return !g_nomeTv.empty() && _wcsnicmp(n.monitorFriendlyDeviceName, g_nomeTv.c_str(), g_nomeTv.size()) == 0;
}

// Fica so com a TV (tv=true) ou so com os outros monitores, e garante um deles em 0,0 (a tela principal).
Config Separar(const Config& c, bool tv) {
    Config r;
    for (auto p : c.p) {
        if (EhTv(p) != tv) continue;
        for (UINT32* idx : {&p.sourceInfo.modeInfoIdx, &p.targetInfo.modeInfoIdx}) {
            if (*idx == DISPLAYCONFIG_PATH_MODE_IDX_INVALID || *idx >= c.m.size()) {
                *idx = DISPLAYCONFIG_PATH_MODE_IDX_INVALID;
                continue;
            }
            r.m.push_back(c.m[*idx]);
            *idx = (UINT32)r.m.size() - 1;
        }
        r.p.push_back(p);
    }
    bool origem = false;
    POINTL d{};
    bool achou = false;
    for (auto& m : r.m) {
        if (m.infoType != DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE) continue;
        auto& q = m.sourceMode.position;
        if (!achou) d = q, achou = true;
        if (!q.x && !q.y) origem = true;
    }
    if (!origem)
        for (auto& m : r.m)
            if (m.infoType == DISPLAYCONFIG_MODE_INFO_TYPE_SOURCE) {
                m.sourceMode.position.x -= d.x;
                m.sourceMode.position.y -= d.y;
            }
    return r;
}

LONG Aplicar(Config& c, UINT32 f) {
    return SetDisplayConfig((UINT32)c.p.size(), c.p.data(), (UINT32)c.m.size(), c.m.empty() ? nullptr : c.m.data(),
                            SDC_USE_SUPPLIED_DISPLAY_CONFIG | SDC_ALLOW_CHANGES | f);
}

bool SoTvAtiva() {
    Config c;
    if (!Ler(QDC_ONLY_ACTIVE_PATHS, c) || c.p.empty()) return false;
    for (auto& p : c.p)
        if (!EhTv(p)) return false;
    return true;
}

bool MontarTv(const Config& ativa, Config& tv) {
    tv = Separar(ativa, true);
    if (!tv.p.empty()) return true;
    Config t;
    if (!Ler(QDC_ALL_PATHS, t)) return false;
    for (auto p : t.p) {
        if (!p.targetInfo.targetAvailable || !EhTv(p)) continue;
        p.flags |= DISPLAYCONFIG_PATH_ACTIVE;
        p.sourceInfo.modeInfoIdx = p.targetInfo.modeInfoIdx = DISPLAYCONFIG_PATH_MODE_IDX_INVALID;
        tv.p = {p};
        tv.m.clear();
        return true;
    }
    return false;
}

#ifndef TESTE

void Guardar(const Config& c) {
    std::vector<BYTE> b(8 + c.p.size() * sizeof(c.p[0]) + c.m.size() * sizeof(c.m[0]));
    UINT32 n[2] = {(UINT32)c.p.size(), (UINT32)c.m.size()};
    memcpy(b.data(), n, 8);
    memcpy(b.data() + 8, c.p.data(), c.p.size() * sizeof(c.p[0]));
    memcpy(b.data() + 8 + c.p.size() * sizeof(c.p[0]), c.m.data(), c.m.size() * sizeof(c.m[0]));
    Wh_SetBinaryValue(L"monitores", b.data(), b.size());
}

bool Recuperar(Config& c) {
    std::vector<BYTE> b(16384);
    size_t t = Wh_GetBinaryValue(L"monitores", b.data(), b.size());
    if (t < 8) return false;
    UINT32 n[2];
    memcpy(n, b.data(), 8);
    if (!n[0] || n[0] > 16 || n[1] > 48 || t != 8 + n[0] * sizeof(DISPLAYCONFIG_PATH_INFO) + n[1] * sizeof(DISPLAYCONFIG_MODE_INFO)) return false;
    c.p.resize(n[0]);
    c.m.resize(n[1]);
    memcpy(c.p.data(), b.data() + 8, n[0] * sizeof(c.p[0]));
    memcpy(c.m.data(), b.data() + 8 + n[0] * sizeof(c.p[0]), n[1] * sizeof(c.m[0]));
    return true;
}

// Volta aos monitores. Salva no Windows, para a TV nao reaparecer como terceira tela ao reiniciar.
bool Desligar() {
    Config c;
    if (Recuperar(c)) {
        LONG r = Aplicar(c, SDC_APPLY | SDC_SAVE_TO_DATABASE);
        Wh_Log(L"voltar ao guardado: %d", r);
        if (r == ERROR_SUCCESS) return true;
    }
    Wh_Log(L"estender: %d", SetDisplayConfig(0, nullptr, 0, nullptr, SDC_APPLY | SDC_TOPOLOGY_EXTEND));
    Sleep(1500);
    Config a;
    if (!Ler(QDC_ONLY_ACTIVE_PATHS, a)) return false;
    c = Separar(a, false);
    if (c.p.empty()) return false;
    LONG r = Aplicar(c, SDC_APPLY | SDC_SAVE_TO_DATABASE);
    Wh_Log(L"so monitores: %d", r);
    return r == ERROR_SUCCESS;
}

// Salva no Windows: quando a energia do notebook pisca, a placa de video refaz as telas pelo que esta salvo, e a imagem fica na TV.
// Por isso, ao desligar, hibernar ou perder a TV, Desligar() salva os monitores de novo.
PCWSTR Ligar(bool guardar = true) {
    Config a, tv;
    if (!Ler(QDC_ONLY_ACTIVE_PATHS, a)) return L"Não consegui ler as telas.";
    if (!MontarTv(a, tv)) return L"Não achei a TV no HDMI. Veja se ela está ligada e se o cabo está encaixado.";
    Config outros = Separar(a, false);
    if (guardar && !outros.p.empty()) Guardar(outros);
    LONG r = Aplicar(tv, SDC_APPLY | SDC_SAVE_TO_DATABASE);
    Wh_Log(L"so tv: %d", r);
    if (r != ERROR_SUCCESS) return L"O Windows não aceitou deixar só a TV.";
    Sleep(1500);
    if (!SoTvAtiva()) {
        Desligar();
        return L"A TV não respondeu. Voltei aos monitores.";
    }
    return nullptr;
}

HICON Desenhar(bool on) {
    using namespace Gdiplus;
    Bitmap b(32, 32, PixelFormat32bppARGB);
    {
        Graphics g(&b);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.Clear(Color(0, 0, 0, 0));
        GraphicsPath p;
        p.AddArc(0.5f, 6.5f, 19.f, 19.f, 90, 180);
        p.AddArc(12.5f, 6.5f, 19.f, 19.f, 270, 180);
        p.CloseFigure();
        SolidBrush f(on ? Color(255, 52, 199, 89) : Color(255, 128, 132, 146)), w(Color(255, 255, 255, 255));
        g.FillPath(&f, &p);
        g.FillEllipse(&w, on ? 15.f : 3.f, 9.f, 14.f, 14.f);
    }
    HICON h = nullptr;
    b.GetHICON(&h);
    return h;
}

void Icone(DWORD acao, PCWSTR aviso = nullptr) {
    NOTIFYICONDATAW d{sizeof(d)};
    d.hWnd = g_wnd;
    d.uID = UID_ICONE;
    if (acao != NIM_DELETE) {
        d.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
        d.uCallbackMessage = WM_ICONE;
        d.hIcon = Desenhar(g_ligado);
        wsprintfW(d.szTip, L"%s: %s", DICA, g_ligado ? L"ON (só na TV)" : L"OFF (monitores)");
        if (aviso) {
            d.uFlags |= NIF_INFO;
            d.dwInfoFlags = NIIF_WARNING;
            lstrcpynW(d.szInfoTitle, DICA, ARRAYSIZE(d.szInfoTitle));
            lstrcpynW(d.szInfo, aviso, ARRAYSIZE(d.szInfo));
        }
    }
    BOOL ok = Shell_NotifyIconW(acao, &d);
    if (!ok && acao == NIM_ADD) ok = Shell_NotifyIconW(NIM_MODIFY, &d);  // a barra avisou que foi recriada, mas o icone ainda estava la
    if (acao == NIM_ADD) g_temIcone = ok;
    if (acao == NIM_DELETE) g_temIcone = false;
    if (d.hIcon) DestroyIcon(d.hIcon);
}

// Deixa o botao sempre a vista, fora da setinha. So na primeira vez: depois vale a escolha do usuario.
void Fixar() {
    if (Wh_GetIntValue(L"fixado", 0)) return;
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Control Panel\\NotifyIconSettings", 0, KEY_READ, &k)) return;
    WCHAR sub[128];
    for (DWORD i = 0;; i++) {
        DWORD n = ARRAYSIZE(sub);
        if (RegEnumKeyExW(k, i, sub, &n, nullptr, nullptr, nullptr, nullptr)) break;
        WCHAR dica[256]{};
        DWORD t = sizeof(dica) - sizeof(WCHAR);
        if (RegGetValueW(k, sub, L"InitialTooltip", RRF_RT_REG_SZ, nullptr, dica, &t) || wcsncmp(dica, DICA, ARRAYSIZE(DICA) - 1)) continue;
        DWORD um = 1;
        if (!RegSetKeyValueW(k, sub, L"IsPromoted", REG_DWORD, &um, sizeof(um))) {
            Wh_SetIntValue(L"fixado", 1);
            Icone(NIM_DELETE);
            Icone(NIM_ADD);
        }
        break;
    }
    RegCloseKey(k);
}

void Procurar(HWND w) {
    if (g_temIcone) return;
    HWND b = FindWindowW(L"Shell_TrayWnd", nullptr);
    DWORD pid = 0;
    if (b) GetWindowThreadProcessId(b, &pid);
    if (pid != GetCurrentProcessId()) return;
    g_ligado = SoTvAtiva();
    if (g_ligado && GetTickCount64() < 180000) Desligar(), g_ligado = SoTvAtiva();  // o PC caiu com a TV ligada
    g_quer = g_ligado;
    Icone(NIM_ADD);
    if (!g_temIcone) return;
    if (!RegisterHotKey(w, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, VK_F12)) Wh_Log(L"atalho ocupado");
    KillTimer(w, T_PROCURA);
    SetTimer(w, T_FIXAR, 3000, nullptr);
}

void Trocar() {
    if (!g_temIcone || GetTickCount64() - g_fimTroca < 1200) return;
    PCWSTR aviso = nullptr;
    if (SoTvAtiva()) {
        if (!Desligar()) aviso = L"Não consegui voltar aos monitores. Use Windows+P.";
    } else {
        aviso = Ligar();
    }
    g_ligado = SoTvAtiva();
    g_quer = g_ligado;
    g_saiu = false;
    Icone(NIM_MODIFY, aviso);
    g_fimTroca = GetTickCount64();
}

// Reserva: se mesmo assim a imagem sair da TV logo depois de a energia piscar, volta para ela. Qualquer outra mudanca (Windows+P, TV desligada) e respeitada.
void Conferir(HWND w) {
    g_ligado = SoTvAtiva();
    if (g_quer && !g_ligado) {
        bool piscou = g_energia && GetTickCount64() - g_energia < 15000;
        if (piscou && g_voltas < 5) {
            g_voltas++;
            PCWSTR erro = Ligar(false);  // as telas ainda podem estar voltando: vale a posicao guardada no clique
            Wh_Log(L"energia piscou, voltando para a TV: %s", erro ? erro : L"ok");
            g_ligado = SoTvAtiva();
            g_fimTroca = GetTickCount64();
            if (!g_ligado) SetTimer(w, T_ESTADO, 2000, nullptr);
        } else {
            g_quer = false;
            Config a, tv;
            g_saiu = Ler(QDC_ONLY_ACTIVE_PATHS, a) && !MontarTv(a, tv);
        }
    } else if (g_ligado && g_saiu) {  // religaram a TV: a imagem nao pula para ela sozinha
        g_saiu = false;
        Desligar();
        g_ligado = SoTvAtiva();
    }
    if (g_temIcone) Icone(NIM_MODIFY);
}

LRESULT CALLBACK Proc(HWND w, UINT m, WPARAM a, LPARAM l) {
    if (m == g_msgBarra && g_msgBarra) {
        g_temIcone = false;
        SetTimer(w, T_PROCURA, 1000, nullptr);
        return 0;
    }
    if (m == g_msgPedido && g_msgPedido) {  // outro programa (o mod controle-tv-lg) pede: 1 = so na TV, 0 = monitores
        if (!!a != SoTvAtiva()) Trocar();
        return 0;
    }
    switch (m) {
        case WM_ICONE:
            if (LOWORD(l) == WM_LBUTTONUP) Trocar();
            return 0;
        case WM_HOTKEY:
            Trocar();
            return 0;
        case WM_ENDSESSION:
            if (a && SoTvAtiva()) g_quer = false, Desligar();
            return 0;
        case WM_POWERBROADCAST:
            if (a == PBT_APMSUSPEND && SoTvAtiva()) g_quer = false, Desligar();
            if (a == PBT_APMPOWERSTATUSCHANGE && g_quer) {
                if (GetTickCount64() - g_energia > 15000) g_voltas = 0;
                g_energia = GetTickCount64();
                SetTimer(w, T_ESTADO, 2500, nullptr);
            }
            return TRUE;
        case WM_DISPLAYCHANGE:
            SetTimer(w, T_ESTADO, 1500, nullptr);
            return 0;
        case WM_TIMER:
            if (a == T_PROCURA) Procurar(w);
            if (a == T_FIXAR) {
                KillTimer(w, T_FIXAR);
                Fixar();
            }
            if (a == T_ESTADO) {
                KillTimer(w, T_ESTADO);
                Conferir(w);
            }
            return 0;
        case WM_SAIR:
            if (g_temIcone) Icone(NIM_DELETE);
            UnregisterHotKey(w, 1);
            DestroyWindow(w);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(w, m, a, l);
}

DWORD WINAPI Linha(void* pronto) {
    Gdiplus::GdiplusStartupInput gi;
    ULONG_PTR gt;
    Gdiplus::GdiplusStartup(&gt, &gi, nullptr);
    HINSTANCE inst;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (PCWSTR)Proc, &inst);
    WNDCLASSW c{};
    c.lpfnWndProc = Proc;
    c.hInstance = inst;
    c.lpszClassName = L"TvNoHdmi_" WH_MOD_ID;
    RegisterClassW(&c);
    g_msgBarra = RegisterWindowMessageW(L"TaskbarCreated");
    g_msgPedido = RegisterWindowMessageW(L"TvNoHdmi.Trocar");
    g_wnd = CreateWindowExW(WS_EX_TOOLWINDOW, c.lpszClassName, L"TvNoHdmi", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    SetEvent((HANDLE)pronto);
    if (g_wnd) {
        SetTimer(g_wnd, T_PROCURA, 1000, nullptr);
        MSG m;
        while (GetMessageW(&m, nullptr, 0, 0) > 0) DispatchMessageW(&m);
    }
    UnregisterClassW(c.lpszClassName, inst);
    Gdiplus::GdiplusShutdown(gt);
    return 0;
}

void LerAjustes() {
    PCWSTR n = Wh_GetStringSetting(L"nomeTv");
    g_nomeTv = n;
    Wh_FreeStringSetting(n);
}

BOOL Wh_ModInit() {
    LerAjustes();
    return TRUE;
}

void Wh_ModAfterInit() {
    HANDLE pronto = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    g_thread = CreateThread(nullptr, 0, Linha, pronto, 0, nullptr);
    if (g_thread) WaitForSingleObject(pronto, 5000);
    CloseHandle(pronto);
}

BOOL Wh_ModSettingsChanged(BOOL* recarregar) {
    *recarregar = TRUE;
    return TRUE;
}

void Wh_ModUninit() {
    if (g_wnd) PostMessageW(g_wnd, WM_SAIR, 0, 0);
    if (g_thread) {
        WaitForSingleObject(g_thread, INFINITE);
        CloseHandle(g_thread);
    }
}

#else  // teste fora do Windhawk: so valida, nao muda tela nenhuma

int main() {
    Config a, tv;
    if (!Ler(QDC_ONLY_ACTIVE_PATHS, a)) return printf("nao li\n"), 1;
    Config o = Separar(a, false);
    printf("telas %zu, outros %zu, so tv ativa %d\n", a.p.size(), o.p.size(), SoTvAtiva());
    printf("validar OFF: %ld\n", Aplicar(o, SDC_VALIDATE));
    if (!MontarTv(a, tv)) return printf("tv nao achada\n"), 1;
    printf("validar ON (modos %zu): %ld\n", tv.m.size(), Aplicar(tv, SDC_VALIDATE));
    Config t2;
    MontarTv(o, t2);
    printf("validar ON a partir do OFF (modos %zu): %ld\n", t2.m.size(), Aplicar(t2, SDC_VALIDATE));
}
#endif
