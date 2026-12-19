#include "fnqpage.h"

#include <QLabel>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>

FnqPage::FnqPage(QWidget *parent)
    : BasicLayout(parent)
{
    // 规则正文用 QTextBrowser 承载（可滚动）；透明背景让外层磨砂面板透出来。
    // 卡片现在铺了背景插画，正文直接压在插画上看不清，所以正文垫一层半透明白色圆角面板(#rulesPanel)
    // 深色模式下 QTextBrowser 默认文字是白色，这里显式指定颜色和等宽字体
    appendContentStyle(QString(
        "#rulesText { background: transparent; border: none; color: #2b2b2b; font-family: '%1'; font-size: 15px; }"
        "#rulesPanel { background-color: rgba(255, 255, 255, 215); border-radius: 10px; }"
        ).arg(uiFontFamily()));

    QLabel *title = new QLabel("游戏规则");
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);
    // 标题位置正好压在插画拱门上，垫一层半透明白色胶囊底保证可读
    title->setStyleSheet("background-color: rgba(255, 255, 255, 215); border-radius: 16px; padding: 2px 18px;");

    // 为了方便，我们这里直接嵌入HTML
    const QString rulesHtml = QStringLiteral(R"HTML(
<h3>一、棋盘与交换</h3>
<ul>
<li>棋盘 8 列 × 8 行，共六种宝石（红、橙、黄、绿、蓝、紫），每种颜色配有不同形状轮廓。</li>
<li>点选相邻两格，或按住一格朝相邻方向拖动超过半格宽度进行交换。</li>
<li>只有能形成匹配的交换才成立；不成立的交换会换回原位，且不扣步数。</li>
</ul>
<h3>二、匹配与消除</h3>
<ul>
<li>横向或纵向连续 3 颗及以上同色宝石即消除。</li>
<li>L 形、T 形匹配合并为一组，只消除一次、只计一次分。</li>
<li>消除后上方宝石下落补位、顶部补充新宝石；若再次连成三连会触发级联继续消除。</li>
</ul>
<h3>三、特殊棋子</h3>
<ul>
<li>四连（直线）→ 直线消除器：清掉整行或整列，横竖由交换方向决定。</li>
<li>五连（直线）→ 彩虹宝石：与相邻宝石交换时清掉场上所有同色宝石。</li>
<li>L 形 / T 形 → 炸弹：清掉以自身为中心的 3×3 区域。</li>
<li>组合：直线 + 直线 = 十字；直线 + 炸弹 = 三行三列；彩虹 + 任意特殊棋子 = 场上该色全部变为该特殊棋子。</li>
</ul>
<h3>四、冰块</h3>
<ul>
<li>冰块覆盖在宝石上，最多两层，每被消除一次减一层。</li>
<li>两层破完后宝石恢复移动；破冰前冰下宝石不参与下落。</li>
</ul>
<h3>五、计分</h3>
<ul>
<li>基础分：每颗宝石 60 分。</li>
<li>同组规模倍率：3 颗 ×1.0，4 颗 ×1.5，5 颗及以上 ×2.0。</li>
<li>级联倍率：第 k 段整体 ×(1 + 0.5×(k−1))，即第 2 段 ×1.5、第 3 段 ×2.0。</li>
<li>特殊棋子额外分：直线 200，炸弹 300，彩虹 500。</li>
<li>步数模式通关每剩 1 步 +100；限时模式每提前 1 秒 +20。</li>
<li>星级：达到目标分的 1.0 / 1.2 / 1.5 倍分别获得一、二、三星。</li>
</ul>
<h3>六、模式</h3>
<ul>
<li>步数模式：20~25 步内达到目标分，步数归零立即结算。</li>
<li>限时模式：倒计时（120 秒起，随关卡递减）归零立即结算。</li>
<li>休闲模式：不限步数与时间，达成目标后手动结束，不计失败、记录最高分。</li>
</ul>
<h3>七、提示与洗牌</h3>
<ul>
<li>空闲 6 秒后自动提示一处可行交换。</li>
<li>连续两次提示同一处时，第三次直接洗牌。</li>
<li>无可行交换时自动洗牌；也可主动洗牌，步数模式扣 1 步。</li>
</ul>
)HTML");

    QTextBrowser *rules = new QTextBrowser();
    rules->setObjectName("rulesText");
    rules->setFrameShape(QFrame::NoFrame);
    rules->viewport()->setAutoFillBackground(false);
    rules->setHtml(rulesHtml);

    // 半透明圆角面板包住规则正文（QTextBrowser 自己画圆角不可靠，用普通 QWidget 承载 QSS 背景）
    QWidget *rulesPanel = new QWidget();
    rulesPanel->setObjectName("rulesPanel");
    rulesPanel->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *panelLayout = new QVBoxLayout(rulesPanel);
    panelLayout->setContentsMargins(10, 8, 10, 8);
    panelLayout->addWidget(rules);

    QPushButton *back = makeArtButton(":/ui/back_btn.png");
    back->setObjectName("backBtn");
    connect(back, &QPushButton::clicked, this, &FnqPage::backClicked);

    m_contentLayout->addWidget(title, 0, Qt::AlignHCenter);
    m_contentLayout->addWidget(rulesPanel, 1);
    m_contentLayout->addWidget(back, 0, Qt::AlignHCenter);
}
