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
    appendContentStyle(
        QString("#rulesText { background: transparent; border: none; color: #263c45; font-family: '%1'; "
                "font-size: 15px; }"
                "#rulesPanel { background-color: rgba(255, 247, 222, 238); border-radius: 10px; }")
            .arg(uiFontFamily()));

    QLabel *title = new QLabel("游戏规则");
    title->setObjectName("pageTitle");
    title->setAlignment(Qt::AlignCenter);
    // 标题位置正好压在插画拱门上，垫一层半透明白色胶囊底保证可读
    title->setStyleSheet(
        "background-color: rgba(255, 247, 222, 238); border-radius: 16px; padding: 2px 18px;");

    // 为了方便，我们这里直接嵌入HTML
    const QString rulesHtml = QStringLiteral(R"HTML(
<h3>一、棋盘与交换</h3>
<ul>
<li>棋盘 8 行 × 8 列，共六种宝石（红、橙、黄、绿、蓝、紫）。</li>
<li>先点一颗宝石选中（高亮），再点上下左右相邻的一颗即交换；重复点同一颗、点不相邻格或格线外取消选中。</li>
<li>可向相邻格拖动。普通交换需形成匹配，彩虹或双特殊可直接交换；不成立的交换会滑回原位：步数模式不扣步，限时模式只消耗时间，休闲模式没有惩罚。</li>
</ul>
<h3>二、匹配与消除</h3>
<ul>
<li>四连生成直线，直线五连及以上生成彩虹，交叉生成炸弹。直线清一行或一列，炸弹清周围九格，彩虹交换清同色。</li>
<li>双直线清十字，直线配炸弹清三行三列，双炸弹清五乘五，双彩虹清全盘。彩虹配直线或炸弹会引爆同色宝石。</li>
<li>冰层阻挡交换和下落。匹配或特效每轮破一层，最后一层与宝石一起清除。过关只需达标。</li>
<li>青色箭头指示推荐交换方向，金色边框标记选中。提示不扣步。主动洗牌在步数模式扣一步。限时不能撤销。回放按稳定回合浏览，保存退出后可从首页继续。</li>
<li>横向或纵向连续 3 颗及以上同色宝石即消除。</li>
<li>L 形、T 形、十字形匹配合并为一组，只消除一次、只计一次分。</li>
<li>消除后上方宝石下落补位、顶部补充新宝石；若再次连成三连及以上会触发级联继续消除（单步最多 20 轮）。</li>
<li>棋盘上不存在任何可行交换时会自动洗牌，不扣步数，限时仍计时。</li>
</ul>
<h3>三、计分</h3>
<ul>
<li>基础分：三消 300，四消 500，五消 800，L / T 形 700，6 颗及以上 1000（每多 1 颗再 +200）。</li>
<li>连击倍率：同一次交换引发的第 1 / 2 / 3 / 4 / 5 轮及以上级联分别 ×1.0 / ×1.5 / ×2.0 / ×2.5 / ×3.0。</li>
<li>每轮得分 = （基础分 + 额外清除每颗 50 分 + 双特殊组合 300 分） × 连击倍率（四舍五入取整），累加为消除得分。</li>
<li>通关奖励：步数模式每剩 1 步 +100；限时模式每剩 1 秒 +20（只有通关才计入）。</li>
<li>星级：按最终得分（消除得分 + 通关奖励）相对目标分 —— 1.0 倍一星、1.2 倍二星、1.5 倍三星；未达目标分即失败，无奖励、0 星。</li>
<li>达到目标分的那一回合结束即结算，想拿高星要在最后一步打出大级联并尽早完成。</li>
<li>休闲模式不设目标分，不计通关奖励与星级，只累计显示每轮得分。</li>
</ul>
<h3>四、模式</h3>
<ul>
<li>步数模式：每关初始 20~25 步，有效交换扣 1 步，无效交换不扣；达到目标分即通关，步数用尽仍未达标判负。</li>
<li>限时模式：每局 100 至 120 秒，交换不限次数；目标分为步数模式的 85%，达到即通关；时间归零仍未达标判负（若棋盘还在播放动画，会等这轮结算播完再判）。</li>
<li>休闲模式不限步数和时间，可暂停、重开，点击结束本局结算最高分。</li>
<li>步数 / 限时模式左上角有暂停按钮，暂停弹窗期间棋盘不可操作，限时模式同时冻结计时；返回按钮会先弹退出确认：取消后继续（限时模式恢复计时），确认退出丢弃当前对局并返回关卡选择页；休闲模式退出确认后直接回模式选择页。</li>
</ul>
<h3>五、关卡与进度</h3>
<li>选关页显示当前模式的星级和最高分。通关后可返回选关或直接进入下一关，失败后可直接重试。</li>
<ul>
<li>步数模式与限时模式各自记录通关进度，互不影响：通关后解锁同模式的下一关；休闲纪录单独保存。</li>
<li>进度保存在程序（exe）同目录的 progress.json 中，同一关保留历史最高分与最高星级。</li>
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
