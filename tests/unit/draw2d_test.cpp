// ============================================================
// draw2d 模块单元测试：2D 图元、位图合成与 Renderer2D 状态栈
//
// 所有像素写入都必须经过 draw2d::plotBlend，scissor 与混合才生效。
// ============================================================
#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "core/color.h"
#include "core/framebuffer.h"
#include "core/image.h"
#include "math/mat3.h"
#include "render/draw2d/blit2d.h"
#include "render/draw2d/renderer2d.h"
#include "render/draw2d/shape2d.h"

using namespace sr;

TEST(Shape2D, FillRectCoversArea)
{
    Framebuffer fb(20, 20, sr::colors::black);
    sr::draw2d::fillRect(fb, 5, 5, 4, 4, sr::colors::red);
    EXPECT_EQ(fb.getPixel(5, 5).r, 255);
    EXPECT_EQ(fb.getPixel(8, 8).r, 255);
    EXPECT_EQ(fb.getPixel(9, 9).r, 0); // 越出矩形
    EXPECT_EQ(fb.getPixel(0, 0).r, 0);
}

TEST(Shape2D, FillCircleCenterAndOutside)
{
    Framebuffer fb(40, 40, sr::colors::black);
    sr::draw2d::fillCircle(fb, 20.0f, 20.0f, 5.0f, sr::colors::green);
    EXPECT_EQ(fb.getPixel(20, 20).g, 255);
    EXPECT_EQ(fb.getPixel(30, 30).g, 0);
}

TEST(Shape2D, ClipRestrictsDrawing)
{
    Framebuffer fb(40, 40, sr::colors::black);
    sr::draw2d::ClipRect clip(0, 0, 20, 40); // 只允许左半屏
    sr::draw2d::fillRect(fb, 10, 10, 20, 5, sr::colors::red, BlendMode::Opaque, &clip);
    EXPECT_EQ(fb.getPixel(15, 12).r, 255); // 裁剪区内
    EXPECT_EQ(fb.getPixel(25, 12).r, 0);   // 裁剪区外被丢弃
}

TEST(Shape2D, FillPolygonCoversInterior)
{
    Framebuffer fb(40, 40, sr::colors::black);
    std::vector<Vec2f> tri = {{5, 5}, {35, 5}, {20, 35}};
    sr::draw2d::fillPolygon(fb, tri, sr::colors::blue);
    EXPECT_EQ(fb.getPixel(20, 12).b, 255); // 三角形内部
    EXPECT_EQ(fb.getPixel(2, 38).b, 0);    // 外部
}

TEST(Shape2D, AlphaBlendMixes)
{
    Framebuffer fb(4, 4, Color(0, 0, 0));
    sr::draw2d::fillRect(fb, 0, 0, 4, 4, Color(200, 200, 200, 128), BlendMode::AlphaBlend);
    Color c = fb.getPixel(1, 1);
    EXPECT_GT(c.r, 60);
    EXPECT_LT(c.r, 160); // 约一半混合
}

// ==================== 2D 位图合成 ====================

TEST(Blit2D, BlitImageCopies)
{
    sr::Image img;
    img.width = 4;
    img.height = 4;
    img.pixels.assign(16, Color(10, 200, 30));
    Framebuffer fb(10, 10, sr::colors::black);
    sr::draw2d::blitImage(fb, img, 3, 3);
    EXPECT_EQ(fb.getPixel(3, 3).g, 200);
    EXPECT_EQ(fb.getPixel(6, 6).g, 200);
    EXPECT_EQ(fb.getPixel(8, 8).g, 0);
}

TEST(Blit2D, TintScales)
{
    Color c = sr::draw2d::tintPixel(Color(200, 100, 50, 255), Color(255, 0, 0, 255));
    EXPECT_EQ(c.r, 200);
    EXPECT_EQ(c.g, 0);
    EXPECT_EQ(c.b, 0);
}

// ==================== Renderer2D ====================

TEST(Renderer2D, FillRectThroughTransform)
{
    Framebuffer fb(60, 60, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::white);
    r.translate(20.0f, 10.0f);
    r.fillRect(0.0f, 0.0f, 10.0f, 10.0f);
    EXPECT_EQ(fb.getPixel(25, 15).r, 255); // 平移后落点
    EXPECT_EQ(fb.getPixel(5, 5).r, 0);
    r.end();
}

TEST(Renderer2D, ScissorClips)
{
    Framebuffer fb(60, 60, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::red);
    r.setScissor(Recti(0, 0, 30, 60));
    r.fillRect(20.0f, 20.0f, 30.0f, 10.0f);
    EXPECT_EQ(fb.getPixel(25, 25).r, 255); // 裁剪区内
    EXPECT_EQ(fb.getPixel(40, 25).r, 0);   // 裁剪区外
    r.end();
}

TEST(Renderer2D, PushPopRestoresColor)
{
    Framebuffer fb(4, 4);
    Renderer2D r;
    r.begin(fb);
    r.setColor(sr::colors::red);
    r.push();
    r.setColor(sr::colors::blue);
    EXPECT_EQ(r.color.b, 255);
    r.pop();
    EXPECT_EQ(r.color.r, 255); // 恢复
    EXPECT_EQ(r.color.b, 0);
    r.end();
}

TEST(Renderer2D, MeasureTextWidth)
{
    Renderer2D r;
    Vec2f m = r.measureText("ABC", 1.0f);
    EXPECT_NEAR(m.x, 6.0f * 3 - 1.0f, 1e-4f);
    EXPECT_NEAR(m.y, 7.0f, 1e-4f);
}

TEST(Renderer2D, TextDrawsPixels)
{
    Framebuffer fb(80, 20, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::white);
    r.text(2.0f, 4.0f, "A", 2.0f);
    int lit = 0;
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 80; ++x)
            if (fb.getPixel(x, y).r > 0)
                ++lit;
    EXPECT_GT(lit, 10);
    r.end();
}

// 字体无关的不变量：scale=2 必须恰好等于把每个字模点放大成 2×2，
// 即亮像素数刚好是 scale=1 的 4 倍。轴对齐快速路径写错一个方向就会破坏它。
TEST(Renderer2D, TextScaleAmplifiesGlyphPixels)
{
    auto countLit = [](const Framebuffer& fb) {
        int lit = 0;
        for (int y = 0; y < fb.height(); ++y)
            for (int x = 0; x < fb.width(); ++x)
                if (fb.getPixel(x, y).r > 0)
                    ++lit;
        return lit;
    };

    Framebuffer small(64, 64, sr::colors::black);
    Framebuffer large(64, 64, sr::colors::black);
    Renderer2D a;
    a.begin(small);
    a.setBlend(BlendMode::Opaque);
    a.setColor(sr::colors::white);
    a.text(4.0f, 4.0f, "A", 1.0f);
    a.end();

    Renderer2D b;
    b.begin(large);
    b.setBlend(BlendMode::Opaque);
    b.setColor(sr::colors::white);
    b.text(4.0f, 4.0f, "A", 2.0f);
    b.end();

    const int smallLit = countLit(small);
    ASSERT_GT(smallLit, 0);
    EXPECT_EQ(countLit(large), smallLit * 4);
}

// 世界坐标含 NaN 时，经 deviceTransform 后仍是 NaN：
// `(int)std::round/floor` 是 UB，必须在取整前拦掉。
TEST(Renderer2D, NaNCoordinatesWriteNoPixels)
{
    Framebuffer fb(32, 32, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::white);

    const float nan = std::numeric_limits<float>::quiet_NaN();
    r.point(nan, 16.0f);
    r.fillRect(nan, 16.0f, 8.0f, 8.0f);
    r.circle(nan, 16.0f, 4.0f);
    r.rectGradient(nan, 16.0f, 8.0f, 8.0f, sr::colors::white, sr::colors::red);
    r.roundedRect(nan, 16.0f, 8.0f, 8.0f, 3.0f, 2.0f);
    r.polygon({{nan, 16.0f}, {16.0f, 16.0f}, {16.0f, 24.0f}}, true, 2.0f);

    sr::Image img;
    img.width = 2;
    img.height = 2;
    img.pixels.assign(4, sr::colors::white);
    const Texture tex(img);
    r.texture(tex, nan, 16.0f, 8.0f, 8.0f);

    int lit = 0;
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            if (fb.getPixel(x, y).r != 0)
                ++lit;
    EXPECT_EQ(lit, 0) << "非有限坐标不得写入任何像素";
    r.end();
}

// 非有限的坐标/半径不得进入 int(floor(...))，也不得画出任何像素。
TEST(Shape2D, NonFiniteParametersAreIgnored)
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    Framebuffer fb(32, 32, sr::colors::black);

    sr::draw2d::fillCircle(fb, nan, 16.0f, 8.0f, sr::colors::white);
    sr::draw2d::fillCircle(fb, 16.0f, 16.0f, nan, sr::colors::white);
    sr::draw2d::fillEllipse(fb, inf, 16.0f, 6.0f, 4.0f, sr::colors::white);
    sr::draw2d::fillRoundedRect(fb, 4.0f, 4.0f, nan, 12.0f, 3.0f, sr::colors::white);
    sr::draw2d::drawRoundedRect(fb, 4.0f, 4.0f, 12.0f, inf, 3.0f, sr::colors::white);
    sr::draw2d::drawEllipse(fb, 16.0f, 16.0f, 1e30f, nan, sr::colors::white);

    int painted = 0;
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            if (fb.getPixel(x, y).r != 0)
                ++painted;
    EXPECT_EQ(painted, 0);
}

// 宽高各 1e38 各自有限，但 `x + w` 会溢出成 inf：
// 必须先夹到屏幕范围再取整，否则 (int)std::ceil(inf) 是 UB，
// 而且整块 1e38 的包围盒会把循环变成实质死循环。
TEST(Shape2D, HugeExtentStaysInsideScreen)
{
    Framebuffer fb(32, 32, sr::colors::black);
    sr::draw2d::fillRoundedRect(fb, 0.0f, 0.0f, 1e38f, 1e38f, 4.0f, sr::colors::white);

    EXPECT_EQ(fb.getPixel(16, 16).r, 255) << "屏幕内应被填充";
    EXPECT_EQ(fb.getPixel(31, 31).r, 255) << "屏幕角落仍应被填充";
}

// 完全透明的 AA 线段不得画出任何像素（旧实现未把源 alpha 乘进边缘权重）。
TEST(Shape2D, AntiAliasedLineRespectsSourceAlpha)
{
    Framebuffer fb(32, 32, sr::colors::black);
    sr::draw2d::drawLineAA(fb, 0, 0, 31, 13, Color(255, 255, 255, 0));

    int lit = 0;
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            if (fb.getPixel(x, y).r != 0 || fb.getPixel(x, y).g != 0 || fb.getPixel(x, y).b != 0)
                ++lit;
    EXPECT_EQ(lit, 0) << "完全透明的线不应画出任何像素";
}

// 旋转态下的贴图与渐变不得静默丢弃（旧实现 texture 直接 return、渐变退化纯色）。
TEST(Blit2D, RotatedTextureAndGradientAreDrawn)
{
    sr::Image img;
    img.width = 2;
    img.height = 2;
    img.pixels.assign(4, Color(255, 0, 0, 255));
    const Texture tex(img);

    Framebuffer fb(64, 64, Color(0, 0, 0));
    const Mat3 xf = Mat3::translate(32.0f, 32.0f) * Mat3::rotate(0.6f) * Mat3::scale(40.0f, 40.0f) *
                    Mat3::translate(-0.5f, -0.5f);
    sr::draw2d::blitTextureTransformed(fb, tex, xf);
    int lit = 0;
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
            if (fb.getPixel(x, y).r > 0)
                ++lit;
    EXPECT_GT(lit, 800) << "旋转贴图未绘制";

    // Renderer2D 层：旋转后渐变必须仍有两种颜色，而不是纯色
    Framebuffer fb2(64, 64, Color(0, 0, 0));
    Renderer2D r2d;
    r2d.begin(fb2);
    r2d.translate(32.0f, 32.0f);
    r2d.rotate(0.5f);
    r2d.rectGradient(-20.0f, -20.0f, 40.0f, 40.0f, Color(0, 0, 0), Color(255, 255, 255), false);
    r2d.end();
    int minV = 255, maxV = 0;
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x)
        {
            const int v = fb2.getPixel(x, y).r;
            minV = std::min(minV, v);
            maxV = std::max(maxV, v);
        }
    EXPECT_LT(minV, 40) << "渐变暗端缺失";
    EXPECT_GT(maxV, 200) << "渐变亮端缺失（旧实现会退化成纯色）";
}

// 目标矩形远超屏幕时必须先裁剪：既不能漏画可见部分，也不能重复/越界写入。
TEST(Blit2D, BlitTextureClipsToTarget)
{
    sr::Image img;
    img.width = 2;
    img.height = 2;
    img.pixels.assign(4, Color(10, 20, 30, 255));
    const Texture tex(img);

    Framebuffer fb(4, 4, Color(0, 0, 0));
    sr::draw2d::blitTexture(fb, tex, -100, -100, 1000, 1000);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            EXPECT_EQ(fb.getPixel(x, y).r, 10) << x << "," << y;

    // 完全在屏外的贴图不得改动任何像素
    Framebuffer untouched(4, 4, Color(7, 7, 7));
    sr::draw2d::blitTexture(untouched, tex, 1000, 1000, 8, 8);
    EXPECT_EQ(untouched.getPixel(0, 0).r, 7);
    EXPECT_EQ(untouched.getPixel(3, 3).r, 7);

    // 部分重叠：只画重叠区
    Framebuffer partial(4, 4, Color(0, 0, 0));
    sr::draw2d::blitTexture(partial, tex, 2, 2, 8, 8);
    EXPECT_EQ(partial.getPixel(2, 2).r, 10);
    EXPECT_EQ(partial.getPixel(3, 3).r, 10);
    EXPECT_EQ(partial.getPixel(1, 1).r, 0);
}

// 纹理贴图必须保留自身 alpha 参与混合（旧实现走 Vec3f 采样后当成不透明）。
TEST(Blit2D, BlitTexturePreservesAlpha)
{
    sr::Image img;
    img.width = 2;
    img.height = 2;
    img.pixels.assign(4, Color(255, 0, 0, 128));
    const Texture tex(img);

    Framebuffer fb(4, 4, Color(0, 0, 255, 255));
    sr::draw2d::blitTexture(fb, tex, 0, 0, 4, 4, sr::colors::white, BlendMode::AlphaBlend);

    const Color c = fb.getPixel(1, 1);
    EXPECT_GT(c.r, 0) << "前景红未混入";
    EXPECT_GT(c.b, 0) << "背景蓝被完全覆盖，说明纹理 alpha 丢失";
}

// 2D 合成必须用 ClampToEdge：2×2 四色图放大到 8×8 时，
// Repeat 会把对边颜色带进边缘列（图集直接串色），四角应保持各自的纯色。
TEST(Blit2D, EdgeSamplingDoesNotWrapToOppositeSide)
{
    sr::Image img;
    img.width = 2;
    img.height = 2;
    // 行 0：左红、右绿；行 1：左蓝、右白
    img.pixels = {Color(255, 0, 0), Color(0, 255, 0), Color(0, 0, 255), Color(255, 255, 255)};
    const Texture tex(img);

    Framebuffer fb(8, 8, Color(0, 0, 0));
    sr::draw2d::blitTexture(fb, tex, 0, 0, 8, 8);

    const Color leftBottom = fb.getPixel(0, 0);
    EXPECT_GT(leftBottom.r, 200) << "左下应为红";
    EXPECT_LT(leftBottom.g, 60) << "左下混入了右侧绿（Repeat 绕回）";

    const Color rightBottom = fb.getPixel(7, 0);
    EXPECT_GT(rightBottom.g, 200) << "右下应为绿";
    EXPECT_LT(rightBottom.r, 60) << "右下混入了左侧红（Repeat 绕回）";

    const Color rightTop = fb.getPixel(7, 7);
    EXPECT_GT(rightTop.r, 200) << "右上应为白";
    EXPECT_GT(rightTop.g, 200);
    EXPECT_GT(rightTop.b, 200);
}

// drawRect 与 blitFramebuffer 此前零调用（全仓只有定义、示例与压测都没用过），
// 属于从未被执行过的公共 API。这里固定它们的输出行为。
TEST(Draw2D, DrawRectOutlinesWithoutFillingCenter)
{
    Framebuffer fb(16, 16, colors::black);
    draw2d::drawRect(fb, 2, 2, 12, 12, colors::white, 2);
    EXPECT_EQ(fb.getPixel(2, 2).r, 255);  // 左下角边框
    EXPECT_EQ(fb.getPixel(13, 2).r, 255); // 右下角边框
    EXPECT_EQ(fb.getPixel(8, 8).r, 0);    // 中心保持背景

    // 厚度超过边长时夹到 min(w,h)：整块填满而不是越界
    Framebuffer small(8, 8, colors::black);
    draw2d::drawRect(small, 0, 0, 8, 8, colors::white, 99);
    EXPECT_EQ(small.getPixel(4, 4).r, 255);
}

TEST(Draw2D, BlitFramebufferRespectsOffset)
{
    Framebuffer dst(8, 8, colors::black);
    Framebuffer src(4, 4, colors::white);
    draw2d::blitFramebuffer(dst, src, 2, 2);

    EXPECT_EQ(dst.getPixel(2, 2).r, 255); // 覆盖区左下
    EXPECT_EQ(dst.getPixel(5, 5).r, 255); // 覆盖区右上
    EXPECT_EQ(dst.getPixel(1, 1).r, 0);   // 偏移之外
    EXPECT_EQ(dst.getPixel(6, 6).r, 0);   // 4x4 只覆盖 [2,6)
}

// 源矩形重载：只搬运 src 的一块，其余部分不参与。
TEST(Draw2D, BlitFramebufferRectCopiesOnlySourceSubRect)
{
    Framebuffer dst(10, 10, colors::black);
    Framebuffer src(6, 6, colors::black);
    // 源图只有左上 3×3 是白的，用来区分"取到了源图的哪一块"
    draw2d::fillRect(src, 0, 3, 3, 3, colors::white);

    draw2d::blitFramebuffer(dst, src, Recti(0, 3, 3, 3), 1, 1);

    EXPECT_EQ(dst.getPixel(1, 1).r, 255); // 白块左下
    EXPECT_EQ(dst.getPixel(3, 3).r, 255); // 白块右上
    EXPECT_EQ(dst.getPixel(0, 0).r, 0);   // 目标偏移之外
    EXPECT_EQ(dst.getPixel(4, 4).r, 0);   // 3×3 只覆盖 [1,4)
}

// 源矩形越界属外部输入：必须夹到源尺寸内，少贴而不是越界读。
TEST(Draw2D, BlitFramebufferRectClampsToSourceSize)
{
    Framebuffer dst(8, 8, colors::black);
    Framebuffer src(4, 4, colors::white);

    draw2d::blitFramebuffer(dst, src, Recti(-2, -2, 100, 100), 0, 0);

    EXPECT_EQ(dst.getPixel(0, 0).r, 255);
    EXPECT_EQ(dst.getPixel(3, 3).r, 255);
    EXPECT_EQ(dst.getPixel(4, 4).r, 0);
}

// 变换矩阵含 NaN：det 亦为 NaN，`abs(det) < eps` 为假会漏拦，
// 旧实现会继续走 (int)std::floor 即 UB。必须显式拒绝。
TEST(Draw2D, BlitImageTransformedRejectsNaNMatrix)
{
    Framebuffer fb(16, 16, colors::black);
    Image img;
    img.width = 4;
    img.height = 4;
    img.pixels.assign(16, colors::white);

    Mat3 bad = Mat3::identity();
    bad.m[0][0] = std::numeric_limits<float>::quiet_NaN();
    draw2d::blitImageTransformed(fb, img, bad, colors::white, false);

    EXPECT_EQ(fb.getPixel(8, 8).r, 0) << "非有限矩阵不得写入任何像素";
}

// 矩阵元素有限但四角达 1e30：直接 (long long)4e30 是 UB。
// 钳到屏幕范围后应正常出图（x 被拉成竖条，y 只在图高内），而不是崩溃或涂屏。
TEST(Draw2D, BlitImageTransformedHandlesHugeFiniteScale)
{
    Framebuffer fb(16, 16, colors::black);
    Image img;
    img.width = 4;
    img.height = 4;
    img.pixels.assign(16, colors::white);

    Mat3 huge = Mat3::identity();
    huge.m[0][0] = 1e30f;
    draw2d::blitImageTransformed(fb, img, huge, colors::white, false);

    EXPECT_EQ(fb.getPixel(1, 1).r, 255) << "x 拉伸后仍应取到图内像素";
    EXPECT_EQ(fb.getPixel(1, 5).r, 0) << "y 超出图高的部分不画";
}

// 缩放 blit 的源坐标必须落回图内，且象限对应不翻转（图像与帧缓冲都是 y 向上）。
TEST(Draw2D, BlitImageScaledMapsQuadrants)
{
    Image img;
    img.width = 2;
    img.height = 2;
    // 行优先、第 0 行在底部：(0,0)=左下，(1,0)=右下，(0,1)=左上，(1,1)=右上
    img.pixels = {colors::red, colors::green, colors::blue, colors::white};

    Framebuffer fb(8, 8, colors::black);
    draw2d::blitImageScaled(fb, img, 0, 0, 8, 8);

    EXPECT_EQ(fb.getPixel(1, 1).r, 255); // 左下 → 红
    EXPECT_EQ(fb.getPixel(1, 1).g, 0);
    EXPECT_EQ(fb.getPixel(6, 1).g, 255); // 右下 → 绿
    EXPECT_EQ(fb.getPixel(1, 6).b, 255); // 左上 → 蓝
}

// 三次贝塞尔必须命中两个端点（分段数不为 1 时容易只画到中间）。
TEST(Draw2D, BezierCubicHitsEndpoints)
{
    Framebuffer fb(32, 32, colors::black);
    draw2d::drawBezierCubic(fb, 2, 2, 10, 28, 20, 4, 30, 30, colors::white, 40);

    EXPECT_GT(fb.getPixel(2, 2).r, 0);   // 起点
    EXPECT_GT(fb.getPixel(30, 30).r, 0); // 终点
}

// 粗线的实际宽度必须等于请求的 thickness。旧实现用 -half..half 铺平行线，
// 偶数厚度会多出一条（thickness=4 画出 5 像素宽），与注释「thickness×thickness」不符。
TEST(Draw2D, LineThickMatchesRequestedWidth)
{
    for (int thickness = 2; thickness <= 5; ++thickness)
    {
        Framebuffer fb(32, 16, colors::black);
        draw2d::drawLineThick(fb, 4, 8, 20, 8, colors::white, thickness);

        int rows = 0;
        for (int y = 0; y < 16; ++y)
            if (fb.getPixel(10, y).r > 0)
                ++rows;
        EXPECT_EQ(rows, thickness) << "thickness=" << thickness;
    }
}

// dash + gap == 0 时 period 为 0，`step % period` 是整数除零。
// drawLineDashed 此前零调用，所以这个入口一次都没被验证过。
TEST(Draw2D, DashedLineHandlesZeroPeriod)
{
    Framebuffer fb(16, 16, colors::black);
    draw2d::drawLineDashed(fb, 0, 8, 15, 8, colors::white, 0, 0);

    int lit = 0;
    for (int x = 0; x < 16; ++x)
        if (fb.getPixel(x, 8).r > 0)
            ++lit;
    EXPECT_GT(lit, 0); // 退化为实线，而不是什么都不画
}

// 负 gap 会被夹到 0：此时 dash=2、period=2，`step % 2` 恒小于 dash，
// 结果退化为实线（与 dash=2、gap=0 等价），而不是周期为负数。
TEST(Draw2D, DashedLineTreatsNegativeGapAsZero)
{
    Framebuffer fb(16, 16, colors::black);
    draw2d::drawLineDashed(fb, 0, 8, 15, 8, colors::white, 2, -5);

    int lit = 0;
    for (int x = 0; x < 16; ++x)
        if (fb.getPixel(x, 8).r > 0)
            ++lit;
    EXPECT_EQ(lit, 16);
}

// ------------------------------------------------------------
// 椭圆 / 圆角矩形 / 描边图元的正常绘制路径。
// 这些入口此前只有 NaN 拒绝路径被测，正常分支没有任何断言，
// 既缺回归保护，也让新增的守卫代码拉低了行覆盖率。
// ------------------------------------------------------------
namespace
{
int countLitPixels(const Framebuffer& fb)
{
    int lit = 0;
    for (int y = 0; y < fb.height(); ++y)
        for (int x = 0; x < fb.width(); ++x)
            if (fb.getPixel(x, y).r > 0)
                ++lit;
    return lit;
}
} // namespace

TEST(Shape2D, FillEllipseCoversCenterNotCorners)
{
    Framebuffer fb(32, 32, sr::colors::black);
    sr::draw2d::fillEllipse(fb, 16.0f, 16.0f, 10.0f, 5.0f, sr::colors::white);

    EXPECT_EQ(fb.getPixel(16, 16).r, 255) << "椭圆中心必须填充";
    EXPECT_EQ(fb.getPixel(3, 16).r, 0) << "水平半径外不得填充";
    EXPECT_EQ(fb.getPixel(16, 27).r, 0) << "垂直半径外不得填充";
    EXPECT_GT(countLitPixels(fb), 50);
}

TEST(Shape2D, DrawEllipseOutlinesWithoutFillingCenter)
{
    Framebuffer fb(32, 32, sr::colors::black);
    sr::draw2d::drawEllipse(fb, 16.0f, 16.0f, 10.0f, 5.0f, sr::colors::white, 1);

    EXPECT_EQ(fb.getPixel(16, 16).r, 0) << "描边不得填充中心";
    EXPECT_GT(countLitPixels(fb), 0) << "描边必须画出像素";
}

TEST(Shape2D, FillRoundedRectRoundsCorners)
{
    Framebuffer fb(32, 32, sr::colors::black);
    sr::draw2d::fillRoundedRect(fb, 4.0f, 4.0f, 24.0f, 24.0f, 10.0f, sr::colors::white);

    EXPECT_EQ(fb.getPixel(16, 16).r, 255) << "中心必须填充";
    EXPECT_EQ(fb.getPixel(16, 4).r, 255) << "直边段必须填充";
    EXPECT_EQ(fb.getPixel(4, 4).r, 0) << "圆角必须切掉尖角";
}

TEST(Shape2D, DrawRoundedRectOutlinesAndRejectsZeroThickness)
{
    Framebuffer outline(32, 32, sr::colors::black);
    sr::draw2d::drawRoundedRect(outline, 4.0f, 4.0f, 24.0f, 24.0f, 10.0f, sr::colors::white, 1);

    EXPECT_EQ(outline.getPixel(16, 4).r, 255) << "直边段必须描边";
    EXPECT_EQ(outline.getPixel(16, 16).r, 0) << "描边不得填充中心";

    Framebuffer zero(32, 32, sr::colors::black);
    sr::draw2d::drawRoundedRect(zero, 4.0f, 4.0f, 24.0f, 24.0f, 10.0f, sr::colors::white, 0);
    EXPECT_EQ(countLitPixels(zero), 0) << "thickness=0 不得画出任何像素";
}

TEST(Shape2D, DrawCircleAndDrawPoint)
{
    Framebuffer ring(32, 32, sr::colors::black);
    sr::draw2d::drawCircle(ring, 16, 16, 8, sr::colors::white, 1);

    EXPECT_EQ(ring.getPixel(24, 16).r, 255) << "圆周右端点必须画出";
    EXPECT_EQ(ring.getPixel(16, 16).r, 0) << "画圆不得填充内部";

    Framebuffer dot(16, 16, sr::colors::black);
    sr::draw2d::drawPoint(dot, 8, 8, sr::colors::white, 3);
    EXPECT_EQ(countLitPixels(dot), 9) << "size=3 的点应覆盖 3×3";
}

TEST(Renderer2D, FillPrimitivesPaint)
{
    Framebuffer fb(32, 32, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::white);

    r.fillTriangle(4.0f, 4.0f, 12.0f, 4.0f, 4.0f, 12.0f);
    r.fillCircle(24.0f, 24.0f, 5.0f);
    r.fillEllipse(10.0f, 24.0f, 6.0f, 3.0f);
    r.end();

    EXPECT_EQ(fb.getPixel(5, 5).r, 255) << "三角形内部必须填充";
    EXPECT_EQ(fb.getPixel(11, 11).r, 0) << "三角形外部不得填充";
    EXPECT_EQ(fb.getPixel(24, 24).r, 255) << "圆内部必须填充";
    EXPECT_EQ(fb.getPixel(10, 24).r, 255) << "椭圆内部必须填充";
}

TEST(Renderer2D, PolygonOutlineDrawsEdgesOnly)
{
    Framebuffer fb(32, 32, sr::colors::black);
    Renderer2D r;
    r.begin(fb);
    r.setBlend(BlendMode::Opaque);
    r.setColor(sr::colors::white);
    r.polygon({{8.0f, 8.0f}, {24.0f, 8.0f}, {24.0f, 24.0f}, {8.0f, 24.0f}}, true, 2.0f);
    r.end();

    EXPECT_EQ(fb.getPixel(16, 8).r, 255) << "上边必须描边";
    EXPECT_EQ(fb.getPixel(16, 16).r, 0) << "内部不得填充";
}

TEST(Renderer2D, TextureAndImagePlacement)
{
    sr::Image img;
    img.width = 4;
    img.height = 4;
    img.pixels.assign(16, sr::colors::white);
    const Texture tex(img);

    Framebuffer withTexture(32, 32, sr::colors::black);
    Renderer2D r1;
    r1.begin(withTexture);
    r1.setBlend(BlendMode::Opaque);
    r1.setColor(sr::colors::white);
    r1.texture(tex, 4.0f, 4.0f, 16.0f, 16.0f);
    r1.end();

    EXPECT_EQ(withTexture.getPixel(12, 12).r, 255) << "纹理应铺满目标矩形";
    EXPECT_EQ(withTexture.getPixel(31, 31).r, 0) << "目标矩形外不得写入";

    Framebuffer withImage(32, 32, sr::colors::black);
    Renderer2D r2;
    r2.begin(withImage);
    r2.setBlend(BlendMode::Opaque);
    r2.setColor(sr::colors::white);
    r2.image(img, 8.0f, 8.0f);
    r2.end();

    EXPECT_EQ(countLitPixels(withImage), 16) << "1:1 image 应恰好写入 4×4 像素";
}

