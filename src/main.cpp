#include "native.hpp"
#include "banners.hpp"
#include <shellapi.h>
#include <commdlg.h>
#include <commctrl.h>
#include <wincodec.h>
#include <fstream>
#include <set>

namespace {
using deck::Theme;
constexpr Color white=0xf6f5ff, muted=0xaaaec5, lilac=0xb299ff;
constexpr int allTab=1, favTab=2, folders=3, audio=4, screen=5, launch=6, like=7, addGame=8, unlink=9, tileBase=100;
const fs::path library = appFolder()/L"games";

wstring normalized(wstring label) {
    int count = NormalizeString(NormalizationD,label.c_str(),int(label.size()),nullptr,0);
    if (count > 0) {
        wstring result(count,L'\0');
        count=NormalizeString(NormalizationD,label.c_str(),int(label.size()),result.data(),count);
        if (count>0) {
            result.resize(count);
            label=std::move(result);
        }
    }
    CharLowerBuffW(label.data(),DWORD(label.size()));
    std::erase_if(label,[](wchar_t c) { return c>=0x300 && c<=0x36f; });
    std::replace(label.begin(),label.end(),L'đ',L'd');
    return label;
}

wstring keyFor(wstring path) {
    CharLowerBuffW(path.data(),DWORD(path.size()));
    unsigned long long hash=14695981039346656037ULL;
    for (auto c : path) hash=(hash^c)*1099511628211ULL;
    return to_wstring(hash);
}

struct Game {
    fs::path file, cover;
    Theme theme=Theme::Custom;
    wstring name, id, query;
    bool linked=false, liked=false, tried=false;
    ComPtr<ID2D1Bitmap> image;
};

class Launcher final : public deck::BannerCanvas {
    Preferences prefs{L"Library"};
    Preferences favorites{L"Favorites"};
    fs::path links=dataFolder()/L"games.ini";
    vector<Game> games;
    vector<int> visible;
    vector<std::pair<int,Rect>> actions;
    int current=-1, hover=0;
    float scroll=0, maxScroll=0, top=0;
    bool onlyLiked=false, mutedGames=false;
    HWND search=nullptr;
    HFONT searchFont=nullptr;
    HBRUSH inputBackground=CreateSolidBrush(RGB(22,24,38));
    HANDLE child=nullptr;
    wstring selectedId;
    int previous=-1;
    Clock::time_point started=Clock::now(),changed{};
    bool motion=false,active=false;
    UINT timerDelay=0;
    ComPtr<ID2D1Layer> transition;

    void updateTimer() {
        bool animate=motion && active && !child && current>=0 && hwnd && !IsIconic(hwnd);
        UINT delay=0;
        if (animate && previous>=0) delay=16;
        else if (animate && games[current].theme!=Theme::Custom) delay=33;
        if (timerDelay==delay) return;
        if (timerDelay) KillTimer(hwnd,1);
        timerDelay=delay && SetTimer(hwnd,1,delay,nullptr) ? delay : 0;
    }
    void readMotion() {
        BOOL enabled=TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
        motion=enabled;
        if (!motion) previous=-1;
        updateTimer();
        repaint();
    }
    void selectGame(int index) {
        if (index==current) return;
        previous=motion && active && index>=0 ? current : -1;
        changed=Clock::now();
        current=index;
        updateTimer();
    }

    void report(const wstring& message) {
        MessageBoxW(hwnd,message.c_str(),L"PixelDeck",MB_OK|MB_ICONINFORMATION);
    }
    bool validFile(const fs::path& path) const {
        std::error_code ec;
        if (!path.is_absolute() || _wcsicmp(path.extension().c_str(),L".exe") ||
            !fs::is_regular_file(path,ec)) return false;
        return !fs::equivalent(path,appFolder()/L"PixelDeck.exe",ec);
    }
    void includeGame(const fs::path& path, bool linked, const wstring& title={}) {
        if (!validFile(path)) return;
        if (std::any_of(games.begin(),games.end(),[&](const Game& g) {
            return !_wcsicmp(g.file.c_str(),path.c_str());
        })) return;
        Game g;
        g.file=path;
        g.name=title.empty() ? path.stem().wstring() : title;
        if (!linked && path.parent_path()!=library) g.theme=deck::themeFor(g.name);
        g.query=normalized(g.name);
        g.linked=linked;
        g.id=keyFor(linked ? path.native() : path.lexically_relative(library).native());
        g.liked=favorites.read(g.id.c_str())!=0;
        for (auto extension : {L".png",L".jpg",L".jpeg"}) {
            auto cover=path;
            cover.replace_extension(extension);
            std::error_code ec;
            if (!fs::is_regular_file(cover,ec) && !linked && path.parent_path()!=library)
                cover=path.parent_path()/(wstring(L"cover")+extension);
            if (fs::is_regular_file(cover,ec)) {
                g.cover=cover;
                break;
            }
        }
        games.push_back(std::move(g));
    }
    void scan() {
        previous=current=-1;
        games.clear();
        std::error_code ec;
        fs::create_directories(library,ec);
        constexpr auto options=fs::directory_options::skip_permission_denied;
        for (fs::directory_iterator it(library,options,ec),end; !ec && it!=end; it.increment(ec)) {
            auto path=it->path();
            std::error_code check;
            if (!it->is_directory(check)) {
                includeGame(path,false);
                continue;
            }
            auto title=path.filename().wstring();
            auto file=path/(title+L".exe");
            if (!validFile(file)) file=path/L"game.exe";
            if (!validFile(file)) {
                // Khi thư mục có nhiều EXE, chỉ nhận file đúng tên để tránh chạy nhầm trình cài đặt.
                vector<fs::path> candidates;
                for (fs::directory_iterator sub(path,options,check); !check && sub!=end; sub.increment(check)) {
                    if (validFile(sub->path())) candidates.push_back(sub->path());
                }
                if (candidates.size()!=1) continue;
                file=candidates.front();
            }
            includeGame(file,false,title);
        }
        vector<wchar_t> names(32768);
        GetPrivateProfileStringW(L"Games",nullptr,L"",names.data(),DWORD(names.size()),links.c_str());
        for (auto key=names.data(); *key; key+=wcslen(key)+1) {
            wchar_t path[32768]{};
            GetPrivateProfileStringW(L"Games",key,L"",path,std::size(path),links.c_str());
            includeGame(path,true);
        }
        std::sort(games.begin(),games.end(),[](const Game& a,const Game& b){return a.query<b.query;});
        filter();
    }
    void filter() {
        wchar_t input[256]{};
        if (search) GetWindowTextW(search,input,std::size(input));
        auto query=normalized(input);
        visible.clear();
        int match=-1;
        for (int i=0;i<int(games.size());++i) {
            if ((onlyLiked && !games[i].liked) || games[i].query.find(query)==wstring::npos) continue;
            if (games[i].id==selectedId) match=i;
            visible.push_back(i);
        }
        selectGame(match<0 && !visible.empty()?visible.front():match);
        updateTimer();
        actions.clear();
        scroll=0;
        repaint();
    }
    void registerFile(const fs::path& file) {
        if (!validFile(file)) {
            report(L"Hãy chọn file .exe của game Windows. Game HTML cần được chuyển sang mã native trước.");
            return;
        }
        for (auto& g : games) {
            if (!_wcsicmp(g.file.c_str(),file.c_str())) {
                selectedId=g.id;
                onlyLiked=false;
                SetWindowTextW(search,L"");
                filter();
                return;
            }
        }
        std::error_code ec;
        if (!fs::exists(links,ec)) {
            // BOM để Windows lưu chính xác đường dẫn tiếng Việt trong file INI.
            std::ofstream stream(links,std::ios::binary);
            stream.write("\xff\xfe",2);
        }
        auto id=keyFor(file.wstring());
        if (!WritePrivateProfileStringW(L"Games",id.c_str(),file.c_str(),links.c_str())) {
            report(L"Không lưu được đường dẫn game.");
            return;
        }
        selectedId=id;
        onlyLiked=false;
        SetWindowTextW(search,L"");
        scan();
    }
    void pickFile() {
        wchar_t file[32768]{};
        OPENFILENAMEW dialog{};
        dialog.lStructSize=sizeof(dialog);
        dialog.hwndOwner=hwnd;
        dialog.lpstrFilter=L"Game Windows (*.exe)\0*.exe\0\0";
        dialog.lpstrTitle=L"Thêm liên kết đến game";
        dialog.lpstrFile=file;
        dialog.nMaxFile=std::size(file);
        dialog.Flags=OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
        if (GetOpenFileNameW(&dialog)) registerFile(file);
    }
    void play() {
        if (current<0 || child) return;
        const auto& g=games[current];
        const bool neon = !g.linked && g.file == library/L"Neon Breaker"/L"Neon Breaker.exe";
        wstring command=L"\""+g.file.wstring()+L"\"";
        if (neon) command+=mutedGames ? L" --library --mute" : L" --library";
        STARTUPINFOW startup{};
        startup.cb=sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(g.file.c_str(),command.data(),nullptr,nullptr,FALSE,0,nullptr,
                            g.file.parent_path().c_str(),&startup,&process)) {
            DWORD code=GetLastError();
            report(L"Không mở được game. Mã lỗi Windows " + to_wstring(code));
            scan();
            return;
        }
        CloseHandle(process.hThread);
        child=process.hProcess;
        selectedId=g.id;
        WritePrivateProfileStringW(L"Library",L"Selected",selectedId.c_str(),prefs.path.c_str());
        ShowWindow(hwnd,SW_HIDE);
        resetDevice();
    }
    void activate(int id) {
        if (id>=tileBase) {
            int index=id-tileBase;
            if (index>=int(games.size())) return;
            if (current==index) return play();
            selectGame(index);
            selectedId=games[index].id;
            scroll=0;
        } else if (id==allTab || id==favTab) {
            onlyLiked=id==favTab;
            SetWindowTextW(search,L"");
            filter();
        } else if (id==folders) {
            ShellExecuteW(hwnd,L"open",library.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
        } else if (id==screen) toggleFullscreen();
        else if (id==launch) play();
        else if (id==addGame) pickFile();
        else if (id==audio) {
            mutedGames=!mutedGames;
            prefs.save(L"MuteNeon",mutedGames);
        } else if (id==like && current>=0) {
            auto& g=games[current];
            g.liked=!g.liked;
            favorites.save(g.id.c_str(),g.liked);
            filter();
        } else if (id==unlink && current>=0 && games[current].linked) {
            const auto key=games[current].id;
            if (MessageBoxW(hwnd,L"Gỡ liên kết này khỏi thư viện? File game vẫn được giữ trên máy.",
                L"PixelDeck",MB_YESNO|MB_ICONQUESTION)==IDYES) {
                WritePrivateProfileStringW(L"Games",key.c_str(),nullptr,links.c_str());
                scan();
            }
        }
        repaint();
    }
    void discardImages() override {
        BannerCanvas::discardImages();
        transition.Reset();
        for (auto& game:games) {
            game.image.Reset();
            game.tried=false;
        }
    }
    void artwork(Game& g,Rect rect,bool thumbnail,float time=-1) {
        if (scene(g.theme,rect,thumbnail,time)) return;
        if (!g.tried && images && !g.cover.empty()) {
            g.tried=true;
            ComPtr<IWICBitmapDecoder> decoder;
            ComPtr<IWICBitmapFrameDecode> frame;
            ComPtr<IWICFormatConverter> converter;
            if (SUCCEEDED(images->CreateDecoderFromFilename(g.cover.c_str(),nullptr,GENERIC_READ,
                    WICDecodeMetadataCacheOnLoad,&decoder)) && SUCCEEDED(decoder->GetFrame(0,&frame)) &&
                SUCCEEDED(images->CreateFormatConverter(&converter)) &&
                SUCCEEDED(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,
                          nullptr,0,WICBitmapPaletteTypeCustom)))
                target->CreateBitmapFromWicBitmap(converter.Get(),nullptr,&g.image);
        }
        if (g.image) {
            auto image=g.image->GetSize();
            float factor=std::max((rect.right-rect.left)/image.width,(rect.bottom-rect.top)/image.height);
            float w=(rect.right-rect.left)/factor, h=(rect.bottom-rect.top)/factor;
            Rect src=box((image.width-w)*(thumbnail?.91f:.54f),(image.height-h)*.28f,w,h);
            if (g.theme==Theme::Neon && !thumbnail && h<image.height*.73f) {
                // Giữ cả thanh đỡ và gạch trong khung siêu rộng.
                float sh=image.height*.73f,sw=image.width*.58f;
                float sy=(image.height-sh)*.28f,sx=image.width-sw;
                float split=wideBackdrop(g.image.Get(),rect,box(0,sy,image.width,sh),sx);
                target->DrawBitmap(g.image.Get(),{split,rect.top,rect.right,rect.bottom},1,
                    D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,box(sx,sy,sw,sh));
            } else target->DrawBitmap(g.image.Get(),rect,1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,src);
            if (g.theme==Theme::Neon && !thumbnail && time>=0) {
                for (int i=0;i<18;++i) {
                    float a=.5f+.5f*std::sin(time*2+i*1.8f);
                    Point p{rect.left+(.39f+.57f*(i*47%101)/100)*(rect.right-rect.left),
                            rect.top+(.05f+.83f*(i*67%103)/102)*(rect.bottom-rect.top)};
                    circle(p,1.1f+a,0xe4faff,a*.76f);
                }
            }
        } else {
            gradient(rect,0x20173f,0x584497,14,true);
            auto p=middle(rect);
            if (!thumbnail) p.x+=(rect.right-rect.left)*.21f;
            icon(box(p.x-100,p.y-80,200,160),0xe7fc,thumbnail?52:110,0xc2aaff);
        }
    }
    void frameArt(Rect rect,float radius) {
        border(inset(rect,-radius/2),0x0c0d16,radius*1.5f,radius+1);
        border(inset(rect,1),0xbeb0ff,radius,1,.24f);
    }
    void title(float x,float y,float unit) {
        // Bộ chữ pixel riêng của Neon Breaker.
        static const std::map<char,std::array<int,7>> letters{
            {'N',{17,25,25,21,19,19,17}}, {'E',{31,16,16,30,16,16,31}},
            {'O',{14,17,17,17,17,17,14}}, {'B',{30,17,17,30,17,17,30}},
            {'R',{30,17,17,30,20,18,17}}, {'A',{14,17,17,31,17,17,17}},
            {'K',{17,18,20,24,20,18,17}}
        };
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for (int row=0;row<2;row++) {
            std::string word=row?"BREAKER":"NEON";
            for (int depth=2;depth>=0;--depth) {
                Color color=depth==2?0x211553:depth==1?(row?0x2267d8:0x8251df):(row?0x65f4ff:0xf4f0ff);
                for (int n=0;n<int(word.size());n++) {
                    auto& glyph=letters.at(word[n]);
                    for (int j=0;j<7;j++) for (int i=0;i<5;i++) {
                        if (glyph[j]&(16>>i))
                            fill(box(x+(6*n+i+depth*.25f)*unit,y+(9*row+j+depth*.57f)*unit,unit,unit),color);
                    }
                }
            }
        }
        target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    }
    void caption(const Game& game,Rect hero,float shift=0) {
        float w=hero.right-hero.left,h=hero.bottom-hero.top,x=hero.left+w*.055f+shift;
        if (game.theme==Theme::Neon) {
            title(x,hero.top+h*.135f,std::min(w*.0085f,h*.022f));
        } else if (game.theme!=Theme::Custom) {
            logo(game.theme,x,hero.top,w,h);
        } else {
            text(box(x,hero.top+h*.135f,w*.43f,h*.35f),game.name,int(clamp(w*.042f,26.f,55.f)),white,800,left);
        }
        auto info=deck::details(game.theme);
        float y=hero.top+h*.565f;
        icon(box(x,y,23,27),0xe7fc,19,info.accent);
        text(box(x+32,y,155,27),info.genre,15,white,600,left);
        if (info.players) {
            float offset=game.theme==Theme::Rush || game.theme==Theme::Sky ? 122.f :
                         game.theme==Theme::Bubble ? 115.f : 99.f;
            circle({x+offset,y+14},2,muted);
            icon(box(x+offset+13,y,24,27),game.theme==Theme::Rush?0xe716:0xe77b,16,info.accent);
            text(box(x+offset+43,y,140,27),info.players,15,white,500,left);
        }
    }
    void drawBanner(Rect hero) {
        auto now=Clock::now();
        float t=motion?std::chrono::duration<float>(now-started).count():-1.f;
        float f=clamp(std::chrono::duration<float>(now-changed).count()/.24f,0.f,1.f);
        target->PushAxisAlignedClip(hero,D2D1_ANTIALIAS_MODE_ALIASED);
        if (previous>=0 && f<1 && !transition) target->CreateLayer(nullptr,&transition);
        auto background=[&](Game& g) {
            artwork(g,hero,false,t);
            scrim(hero,g.theme);
        };
        if (previous>=0 && f<1 && transition) {
            background(games[previous]);
            auto params=D2D1::LayerParameters(hero);
            params.opacity=f*f*(3-2*f);
            target->PushLayer(params,transition.Get());
            background(games[current]);
            target->PopLayer();
            // Tranh hòa vào nhau, chữ cũ phải biến mất trước khi hiện chữ mới.
            float u=std::abs(2*f-1);
            params.opacity=u*(2-u);
            target->PushLayer(params,transition.Get());
            caption(games[f<.5f?previous:current],hero,(f<.5f?-12:12)*(1-params.opacity));
            target->PopLayer();
        } else {
            previous=-1;
            updateTimer();
            background(games[current]);
            caption(games[current],hero);
        }
        target->PopAxisAlignedClip();
        frameArt(hero,22);
    }
    int hit() const {
        for (const auto& [id,r]:actions) if (inside(r,pointer)) return id;
        return 0;
    }
    bool clickable() const override { return hit()!=0; }
    void button(int id, Rect r, wchar_t glyph, bool active=false) {
        actions.emplace_back(id,r);
        if (hover==id) fill(r,0x292941,11);
        icon(r,glyph,20,active?lilac:hover==id?white:muted);
    }
    float margin() const { return std::max(26.f,width*.047f); }
    float heroHeight() const { return clamp(std::min(height*.47f,width*.36f),223.f,525.f); }
    float headerHeight() const { return clamp(height*.091f,56.f,84.f); }
    float heroTop() const { return headerHeight()+clamp(height*.03f,14.f,32.f); }
    float headingY() const { return heroTop()+heroHeight()+clamp(height*.036f,15.f,38.f); }
    Rect searchBox() const {
        float w=clamp(width*.22f,196.f,288.f);
        return box(width-margin()-w,headingY(),w,40);
    }
    void resized() override {
        if (!search) return;
        auto r=searchBox();
        int fontHeight=-int(std::round(15*scale));
        HFONT f=CreateFontW(fontHeight,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                   OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        SendMessageW(search,WM_SETFONT,reinterpret_cast<WPARAM>(f),TRUE);
        if (searchFont) DeleteObject(searchFont);
        searchFont=f;
        MoveWindow(search,int((r.left+38)*scale),int((r.top+9)*scale),
                   int((r.right-r.left-53)*scale),int(22*scale),TRUE);
        actions.clear();
    }
    void draw() override {
        actions.clear();
        float marginX=margin(), areaWidth=width-2*marginX;
        float header=headerHeight();
        fill(box(0,0,width,header),0x0e0f19);
        line({0,header},{width,header},0x20202e);
        float mid=header/2;
        const char* mascot[]={"..#####..",".#######.","#########","##..#..##","##..#..##",
                              "#########","###...###","#########","##.###.##"};
        for (int y=0;y<9;y++) for(int x=0;x<9;x++) if (mascot[y][x]=='#')
            fill(box(marginX+x*3.5f,mid-16+y*3.5f,3.6f,3.6f),y<4?0xc5b0ff:0x9f79ff);
        text(box(marginX+32,0,72,header),L"Pixel",24,white,800,right);
        text(box(marginX+104,0,76,header),L"Deck",24,lilac,800,left);
        for (int i=0;i<2;i++) {
            int id=i?favTab:allTab;
            float x=width/2-127+i*134;
            Rect r=box(x,0,116,header);
            bool chosen=onlyLiked==bool(i);
            Color color=chosen?lilac:hover==id?white:muted;
            actions.emplace_back(id,r);
            icon(box(x,0,30,header),i?0xeb51:0xe80a,18,color);
            text(box(x+35,0,84,header),i?L"Yêu thích":L"Thư viện",16,color,600,left);
            if (chosen) fill(box(x,header-3,111,3),lilac,1);
        }
        Rect folder=box(width-marginX-140,mid-21,42,42);
        actions.emplace_back(folders,folder);
        if (hover==folders) fill(folder,0x292941,11);
        auto folderColor=hover==folders?white:muted;
        float fx=folder.left+12;
        border(box(fx,mid-5,18,13),folderColor,2,1.55f);
        line({fx,mid-3},{fx,mid-8},folderColor,1.55f);
        line({fx-.6f,mid-8},{fx+7,mid-8},folderColor,1.55f);
        line({fx+6.5f,mid-8},{fx+10,mid-5},folderColor,1.55f);
        if (current>=0 && games[current].theme==Theme::Neon)
            button(audio,box(width-marginX-91,mid-21,42,42),mutedGames?0xe74f:0xe767,mutedGames);
        button(screen,box(width-marginX-42,mid-21,42,42),fullscreen?0xe73f:0xe740);

        float y=heroTop(), h=heroHeight();
        Rect hero=box(marginX,y,areaWidth,h);
        if (current>=0) {
            Game& game=games[current];
            drawBanner(hero);
            float x=marginX+areaWidth*.055f;
            float buttonH=clamp(h*.15f,41.f,55.f);
            float playY=y+h*.73f;
            Rect playRect=box(x,playY,164,buttonH);
            fill(playRect,hover==launch?0xa080ff:0x875ff2,13);
            border(inset(playRect,.5f),0xc4adff,13,1,.48f);
            actions.emplace_back(launch,playRect);
            icon(box(x+20,playY,29,buttonH),0xe768,18,white);
            text(box(x+53,playY,110,buttonH),L"Chơi ngay",17,white,700,left);
            Rect heart=box(x+178,playY,buttonH,buttonH);
            fill(heart,hover==like?0x443261:0x201c42,13,.92f);
            border(heart,0x8177a4,13);
            icon(heart,game.liked?0xeb52:0xeb51,22,game.liked?0xff7eae:white);
            actions.emplace_back(like,heart);
            if (game.linked) {
                Rect remove=box(hero.right-163,hero.bottom-51,144,36);
                actions.emplace_back(unlink,remove);
                fill(remove,hover==unlink?0x57335c:0x17162a,10,.94f);
                text(remove,L"Gỡ liên kết",14,white,600);
            }
        } else {
            gradient(hero,0x181b31,0x332753,20,true);
            icon(box(marginX,y+h*.15f,areaWidth,h*.28f),0xe7fc,48,lilac);
            text(box(marginX,y+h*.45f,areaWidth,37),GetWindowTextLengthW(search)?L"Không tìm thấy game":
                onlyLiked?L"Bạn chưa yêu thích game nào":L"Thêm game đầu tiên",24,white,700);
            text(box(marginX,y+h*.45f+42,areaWidth,28),L"Kéo thả file .exe vào cửa sổ để thêm vào thư viện",15,muted);
        }
        auto input=searchBox();
        fill(input,0x161826,11);
        border(input,GetFocus()==search?lilac:0x2b2e41,11);
        icon(box(input.left+6,input.top,28,40),0xe721,16,muted);
        text(box(marginX,headingY(),300,40),onlyLiked?L"Game yêu thích":L"Tất cả game",24,white,700,left);
        top=headingY()+57;
        int columns=std::max(3,int((areaWidth+20)/263));
        float gap=22, w=(areaWidth-gap*(columns-1))/columns;
        float tileH=std::min(w/1.86f,std::max(96.f,height-top-55));
        float rowH=tileH+60;
        int count=int(visible.size())+1;
        maxScroll=std::max(0.f,top+((count-1)/columns+1)*rowH-height-8);
        scroll=clamp(scroll,0.f,maxScroll);
        target->PushAxisAlignedClip(box(0,top-6,width,height-top+6),D2D1_ANTIALIAS_MODE_ALIASED);
        for (int i=0;i<count;i++) {
            float tileX=marginX+(i%columns)*(w+gap);
            float tileY=top+(i/columns)*rowH-scroll;
            if (tileY+tileH+38<top || tileY>height) continue;
            auto tile=box(tileX,tileY,w,tileH);
            Rect area=tile;
            area.top=std::max(top-5,tileY);
            if (i==count-1) {
                actions.emplace_back(addGame,area);
                fill(tile,hover==addGame?0x211d36:0x131420,14);
                border(tile,hover==addGame?lilac:0x3b3d59,14,1.4f);
                icon(box(tileX,tileY+tileH*.5f-36,w,36),0xe710,23,lilac);
                text(box(tileX,tileY+tileH*.5f+6,w,24),L"Thêm game",16,white,600);
            } else {
                int index=visible[i];
                const int id=tileBase+index;
                area.bottom+=37;
                actions.emplace_back(id,area);
                Game& game=games[index];
                artwork(game,tile,true);
                frameArt(tile,14);
                if (index==current || hover==id) border(inset(tile,-3),index==current?lilac:white,17,2);
                text(box(tileX,tile.bottom+8,w-25,27),game.name,16,white,600,left);
                if (game.liked) icon(box(tile.right-20,tile.bottom+8,20,27),0xeb52,15,0xff7eae);
            }
        }
        target->PopAxisAlignedClip();
        if (maxScroll>0) {
            float trackHeight=height-top;
            float thumbHeight=trackHeight*trackHeight/(trackHeight+maxScroll);
            fill(box(width-12,top+scroll/maxScroll*(trackHeight-thumbHeight),5,thumbHeight),0x514f70,2);
        }
    }
    LRESULT handle(UINT msg,WPARAM wp,LPARAM lp) override {
        switch(msg) {
        case WM_DROPFILES: {
            auto drop=reinterpret_cast<HDROP>(wp);
            UINT count=DragQueryFileW(drop,0xffffffff,nullptr,0);
            for (UINT i=0;i<count;i++) {
                wchar_t name[32768]{};
                DragQueryFileW(drop,i,name,std::size(name));
                registerFile(name);
            }
            DragFinish(drop);
            return 0;
        }
        case WM_ACTIVATE:
            active=LOWORD(wp)!=WA_INACTIVE;
            if (active && !child && search) scan();
            if (!active) previous=-1;
            updateTimer();
            repaint();
            break;
        case WM_SIZE:
            updateTimer();
            break;
        case WM_SETTINGCHANGE:
            readMotion();
            break;
        case WM_TIMER:
            if (wp==1 && timerDelay) repaint();
            break;
        case WM_COMMAND:
            if (reinterpret_cast<HWND>(lp)==search && HIWORD(wp)==EN_CHANGE) filter();
            repaint();
            return 0;
        case WM_CTLCOLOREDIT: {
            auto dc=reinterpret_cast<HDC>(wp);
            SetTextColor(dc,RGB(245,245,255));
            SetBkColor(dc,RGB(22,24,38));
            return reinterpret_cast<LRESULT>(inputBackground);
        }
        case WM_LBUTTONDOWN: SetFocus(hwnd); activate(hit()); return 0;
        case WM_MOUSEMOVE:
            if (hover!=hit()) { hover=hit(); repaint(); }
            return 0;
        case WM_MOUSEWHEEL:
            scroll=clamp(scroll-GET_WHEEL_DELTA_WPARAM(wp)*.88f,0.f,maxScroll);
            hover=0;
            repaint();
            return 0;
        case WM_KEYDOWN:
            if (wp==VK_F5) scan();
            if (wp==VK_RETURN && !(lp&(1LL<<30))) play();
            if (wp==VK_ESCAPE && fullscreen) toggleFullscreen();
            if (wp==VK_LEFT || wp==VK_RIGHT) {
                auto it=std::find(visible.begin(),visible.end(),current);
                if (it!=visible.end()) {
                    int index=int(it-visible.begin())+(wp==VK_LEFT?-1:1);
                    if (index>=0 && index<int(visible.size())) activate(tileBase+visible[index]);
                }
            }
            return 0;
        }
        return Window::handle(msg,wp,lp);
    }
public:
    ~Launcher() {
        if (child) CloseHandle(child);
        if (searchFont) DeleteObject(searchFont);
        DeleteObject(inputBackground);
    }
    int run(int mode) {
        CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&images));
        wchar_t saved[64]{};
        GetPrivateProfileStringW(L"Library",L"Selected",L"",saved,std::size(saved),prefs.path.c_str());
        selectedId=saved;
        mutedGames=prefs.read(L"MuteNeon")!=0;
        scan();
        if (!open(L"PixelDeckNative",L"PixelDeck",1240,870,770,565,mode)) return 1;
        readMotion();
        DragAcceptFiles(hwnd,TRUE);
        search=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,0,0,0,0,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        SendMessageW(search,EM_SETLIMITTEXT,254,0);
        SendMessageW(search,EM_SETCUEBANNER,TRUE,reinterpret_cast<LPARAM>(L"Tìm game..."));
        resized();
        while (running) {
            DWORD result=MsgWaitForMultipleObjectsEx(child?1:0,&child,INFINITE,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
            if (child && result==WAIT_OBJECT_0) {
                CloseHandle(child);
                child=nullptr;
                ShowWindow(hwnd,SW_SHOW);
                SetForegroundWindow(hwnd);
                SetFocus(hwnd);
                scan();
            }
            MSG msg;
            while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT) return 0;
                if (msg.message==WM_KEYDOWN) {
                    if (msg.wParam=='F' && GetKeyState(VK_CONTROL)<0) {
                        SetFocus(search);
                        SendMessageW(search,EM_SETSEL,0,-1);
                        continue;
                    }
                    if (msg.hwnd==search) {
                        if (msg.wParam==VK_ESCAPE) { SetWindowTextW(search,L""); SetFocus(hwnd); continue; }
                        if (msg.wParam==VK_RETURN || msg.wParam==VK_F5 || msg.wParam==VK_F11) {
                            SendMessageW(hwnd,msg.message,msg.wParam,msg.lParam);
                            continue;
                        }
                    }
                }
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        return 0;
    }
};
}

int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int mode) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 1;
    int result=Launcher().run(mode);
    CoUninitialize();
    return result;
}
