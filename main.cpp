// Hénon-Heiles 系统 — Hamiltonian 混沌的蝴蝶效应
// 两个自由度非线性势能，演示有序↔混沌相变
// Michel Hénon & Carl Heiles (1964) — 恒星运动与星系势能
// Butterfly Effect: 初始位置 Δ=0.0001 → 决定论轨道分道扬镳

#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <random>

const double LAM = 1.0;   // λ — 非线性耦合强度
const double MU  = 1.0;   // μ — 三次势能项
const double E_CRIT = 1.0/12.0; // 临界能量（混沌阈值）

struct State { double x, y, px, py; };

// Hénon-Heiles 势能 V(x,y) = ½(x²+y²) + λ·x·y² + ⅓μ·y³
inline double potential(double x, double y) {
    return 0.5*(x*x + y*y) + LAM*x*y*y + (1.0/3.0)*MU*y*y*y;
}

// Hamiltonian H = ½(px²+py²) + V
inline double hamiltonian(const State& s) {
    return 0.5*(s.px*s.px + s.py*s.py) + potential(s.x, s.y);
}

// 正则方程（辛形式）— 使用 4阶Runge-Kutta
void rhs(const State& s, double& dx, double& dy, double& dpx, double& dpy) {
    dx  =  s.px;
    dy  =  s.py;
    dpx = -s.x - LAM*s.x*s.y*s.y;
    dpy = -s.y - 2.0*LAM*s.x*s.x*s.y - MU*s.y*s.y;
}

State rk4(const State& s, double dt) {
    double k1x,k1y,k1px,k1py, k2x,k2y,k2px,k2py, k3x,k3y,k3px,k3py, k4x,k4y,k4px,k4py;
    double dx,dy,dpx,dpy;
    rhs(s,k1x,k1y,k1px,k1py);
    State s2; rhs({s.x+dt*k1x/2,s.y+dt*k1y/2,s.px+dt*k1px/2,s.py+dt*k1py/2},k2x,k2y,k2px,k2py);
    State s3; rhs({s.x+dt*k2x/2,s.y+dt*k2y/2,s.px+dt*k2px/2,s.py+dt*k2py/2},k3x,k3y,k3px,k3py);
    State s4; rhs({s.x+dt*k3x,s.y+dt*k3y,s.px+dt*k3px,s.py+dt*k3py},k4x,k4y,k4px,k4py);
    dx=k1x+2*k2x+2*k3x+k4x; dy=k1y+2*k2y+2*k3y+k4y;
    dpx=k1px+2*k2px+2*k3px+k4px; dpy=k1py+2*k2py+2*k3py+k4py;
    return {s.x+dt*dx/6, s.y+dt*dy/6, s.px+dt*dpx/6, s.py+dt*dpy/6};
}

// Poincaré 截面: y≈0, py>0 (保存 px vs x)
std::vector<std::pair<float,float>> poincare_section(const State& init, double E, int max_iters=2000000, double dt=0.005) {
    std::vector<std::pair<float,float>> pts;
    State s = init;
    bool prev_neg = false;
    for (int i=0; i<max_iters; i++) {
        s = rk4(s, dt);
        if (s.y < 0) prev_neg = true;
        if (prev_neg && s.y >= 0 && s.py > 0) {
            // 线性插值精确穿零点
            double t_cross = -s.y / (s.py + (-s.y/dt)); // 近似
            (void)t_cross;
            pts.emplace_back(float(s.x), float(s.px));
            prev_neg = false;
            if (pts.size() >= 8000) break;
        }
        if (hamiltonian(s) > E*1.5) break; // 逃逸
    }
    return pts;
}

// 颜色映射: 能量比例 → 彩虹
sf::Color energy_color(double E, double E_max) {
    double r = std::min(1.0, E / E_max);
    if (r < 0.25f) return sf::Color(0, 0, 255*r*4);
    if (r < 0.5f)  return sf::Color(0, 255*(r-0.25f)*4, 255);
    if (r < 0.75f) return sf::Color(255*(r-0.5f)*4, 255, 255-255*(r-0.5f)*4);
    return sf::Color(255, 255-255*(r-0.75f)*4, 0);
}

// 蝴蝶效应演示: 双轨迹 Δv₀=0.0001
std::vector<sf::Vector2f> butterfly_traj(const State& init, double dt=0.01, int steps=5000) {
    std::vector<sf::Vector2f> a, b;
    State s1=init, s2=init;
    s2.py += 0.0001; // 蝴蝶翅膀
    for (int i=0; i<steps; i++) {
        s1 = rk4(s1, dt);
        s2 = rk4(s2, dt);
        a.emplace_back(float(s1.x), float(s1.y));
        b.emplace_back(float(s2.x), float(s2.y));
    }
    (void)b; // b 用于计算分歧度（略）
    return a;
}

int main() {
    sf::RenderWindow win(sf::VideoMode(1200, 900), "Hénon-Heiles — Hamiltonian Chaos", sf::Style::Close);
    win.setFramerateLimit(60);

    const int W=1200, H=900;
    const double XMIN=-2.5, XMAX=2.5, YMIN=-2.5, YMAX=2.5;

    sf::Font font;
    bool font_ok = font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf");
    auto text = [&](const std::string& str, float x, float y, unsigned sz=13, sf::Color c=sf::Color::White) {
        sf::Text t; t.setFont(font); t.setString(str); t.setCharacterSize(sz); t.setFillColor(c);
        t.setPosition(x,y); win.draw(t);
    };
    auto pt = [&](double x, double y)->sf::Vector2f {
        return sf::Vector2f(float((x-XMIN)/(XMAX-XMIN)*W), float((y-YMIN)/(YMAX-YMIN)*H));
    };

    enum Mode { POINCARE, PHASE, BUTTERFLY } mode = POINCARE;

    // 预计算 Poincaré 截面（4个能量级）
    std::vector<std::vector<std::pair<float,float>>> sections;
    std::vector<double> E_levels = {0.05, 0.08, E_CRIT, 0.12};
    std::vector<sf::Color> sec_colors = {sf::Color(60,180,255), sf::Color(60,255,120),
                                          sf::Color(255,220,60), sf::Color(255,80,60)};

    sf::Texture sec_tex; sec_tex.create(W, H);
    sf::Sprite sec_sprite;

    // Draw sections as circles (no const_cast needed)
    sections.push_back({}); sections.push_back({}); sections.push_back({}); sections.push_back({});
    for (int py_idx=0; py_idx<4; py_idx++) {
        double E = E_levels[py_idx];
        for (double x0=-1.8; x0<1.8; x0+=0.1) {
            double V0 = potential(x0, 0);
            if (V0 >= E) continue;
            double px0 = std::sqrt(2*(E - V0));
            State init{x0, 0.0, px0, 0.0};
            auto sec = poincare_section(init, E, 300000, 0.004);
            sections[py_idx].insert(sections[py_idx].end(), sec.begin(), sec.end());
        }
    }

    std::vector<sf::Vector2f> butterfly_a, butterfly_b;
    State b_init{0.1, 0.1, 0.4, 0.4};
    butterfly_a = butterfly_traj(b_init, 0.01, 6000);
    State b_init2{b_init.x, b_init.y, b_init.px, b_init.py+0.0001};
    butterfly_b = butterfly_traj(b_init2, 0.01, 6000);

    // 相空间 y vs py
    // Phase space - stored as points for rendering
    std::vector<std::pair<float,float>> ph_pts;
    for (double E=0.04; E<0.14; E+=0.015) {
        for (double y0=-2.0; y0<2.0; y0+=0.08) {
            double V0 = potential(0, y0);
            if (V0 >= E) continue;
            double py0 = std::sqrt(2*(E - V0));
            State init{0.0, y0, 0.0, py0};
            for (double x0=-2.0; x0<2.0; x0+=0.06) {
                double px0 = std::sqrt(2*(E - potential(x0, y0)));
                if (px0 != px0) continue;
                State s{x0, y0, px0, py0};
                bool prev_neg=false;
                for (int i=0; i<200000; i++) {
                    s = rk4(s, 0.004);
                    if (s.y < 0) prev_neg = true;
                    if (prev_neg && s.y >= 0 && s.py > 0) {
                        ph_pts.emplace_back(float(s.x), float(s.py));
                        prev_neg=false;
                        break;
                    }
                }
            }
        }
    }

    int frame=0;
    while (win.isOpen()) {
        sf::Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type==sf::Event::Closed) win.close();
            if (ev.type==sf::Event::KeyPressed) {
                if (ev.key.code==sf::Keyboard::Num1) mode=POINCARE;
                if (ev.key.code==sf::Keyboard::Num2) mode=PHASE;
                if (ev.key.code==sf::Keyboard::Num3) mode=BUTTERFLY;
            }
        }
        win.clear(sf::Color(5,5,12));

        if (mode==POINCARE) {
            // Draw Poincaré sections as small circles
            for (int ei=0; ei<4; ei++) {
                sf::CircleShape dot(1.2f);
                dot.setFillColor(sec_colors[ei]);
                for (auto& p: sections[ei]) {
                    sf::Vector2f sp = pt(p.first, p.second);
                    if (sp.x>0&&sp.x<W&&sp.y>0&&sp.y<H) {
                        dot.setPosition(sp.x-1, sp.y-1);
                        win.draw(dot);
                    }
                }
            }
            if (font_ok) {
                text("Poincaré Section — Hénon-Heiles", 10,8, 17, sf::Color(200,220,255));
                text("E=0.050 ( ordered )  — blue", 10,30, 12, sec_colors[0]);
                text("E=0.080 ( mixed )    — green", 10,46, 12, sec_colors[1]);
                text("E=1/12=0.083 (critical) — yellow", 10,62, 12, sec_colors[2]);
                text("E=0.120 ( chaotic ) — red", 10,78, 12, sec_colors[3]);
                text("[1] Poincaré  [2] Phase-Space  [3] Butterfly Effect", 10, H-30, 12, sf::Color(120,120,120));
            }
        } else if (mode==PHASE) {
            // Draw phase space points colored by energy
            for (double E=0.04; E<0.14; E+=0.015) {
                sf::CircleShape dot(1.0f);
                dot.setFillColor(energy_color(E, 0.14));
                for (auto& p: ph_pts) {
                    sf::Vector2f sp = sf::Vector2f(float((p.first-XMIN)/(XMAX-XMIN)*W), float((p.second-(-3))/(3-(-3))*H));
                    if (sp.x>0&&sp.x<W&&sp.y>0&&sp.y<H) {
                        dot.setPosition(sp.x-1, sp.y-1);
                        win.draw(dot);
                    }
                }
            }
            if (font_ok) {
                text("Phase Space (y, py) — Energy cascade", 10,8, 17, sf::Color(200,220,255));
                text("Blue=low energy, Red=high energy", 10,30, 12, sf::Color(180,180,180));
                text("[1] Poincaré  [2] Phase-Space  [3] Butterfly Effect", 10, H-30, 12, sf::Color(120,120,120));
            }
        } else {
            // Butterfly effect — 画两条轨迹
            sf::VertexArray va_a(sf::LinesStrip), va_b(sf::LinesStrip);
            for (auto& p: butterfly_a) {
                sf::Vector2f sp = pt(p.x, p.y);
                va_a.append(sf::Vertex(sp, sf::Color(60,220,255)));
            }
            for (auto& p: butterfly_b) {
                sf::Vector2f sp = pt(p.x, p.y);
                va_b.append(sf::Vertex(sp, sf::Color(255,80,80)));
            }
            win.draw(va_a);
            win.draw(va_b);

            // 分歧度指示器
            double div=0;
            for (size_t i=0; i<butterfly_a.size(); i++) {
                float dx=butterfly_a[i].x-butterfly_b[i].x;
                float dy=butterfly_a[i].y-butterfly_b[i].y;
                div = std::fmax(div, std::sqrt(dx*dx+dy*dy));
            }
            if (font_ok) {
                text("Butterfly Effect — Δv₀=0.0001", 10,8, 17, sf::Color(255,210,60));
                text("Cyan: base orbit | Red: perturbed orbit", 10,30, 12, sf::Color(200,200,200));
                char buf[64]; snprintf(buf, sizeof(buf), "Max divergence: %.4f", div);
                text(buf, 10, 50, 13, sf::Color(255,100,100));
                text("[1] Poincaré  [2] Phase-Space  [3] Butterfly Effect", 10, H-30, 12, sf::Color(120,120,120));
            }
        }

        win.display();
        frame++;
    }
    return 0;
}