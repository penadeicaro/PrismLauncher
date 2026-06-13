#include "ProjectItem.h"

#include <QApplication>

#include <QDebug>
#include <QIcon>
#include <QPainter>
#include "Common.h"

ProjectItemDelegate::ProjectItemDelegate(QWidget* parent) : QStyledItemDelegate(parent) {}

void ProjectItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    painter->save();

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    auto isInstalled = index.data(UserDataTypes::INSTALLED).toBool();
    auto isChecked = opt.checkState == Qt::Checked;
    auto isSelected = option.state & QStyle::State_Selected;

    const QStyle* style = opt.widget == nullptr ? QApplication::style() : opt.widget->style();

    auto rect = opt.rect;

    bool windows = style->objectName().startsWith("windows");

    if (!windows)
        style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, opt.widget);

    if (isSelected) {
        if (windows)
            painter->fillRect(rect, opt.palette.highlight());

        painter->setPen(opt.palette.highlightedText().color());
    }

    if (opt.features & QStyleOptionViewItem::HasCheckIndicator) {
        QStyleOptionViewItem checkboxOpt = makeCheckboxStyleOption(opt, style);
        style->drawPrimitive(QStyle::PE_IndicatorItemViewItemCheck, &checkboxOpt, painter, opt.widget);
    }

    if (!isSelected && !isChecked && isInstalled) {
        painter->setOpacity(0.4);  // Fade out the entire item
    }

    // Layout as a vertical "card": checkbox in top-left corner, icon centered at top,
    // title below the icon, description below the title.
    const int padding = 6;

    if (opt.features & QStyleOptionViewItem::HasCheckIndicator) {
        QStyleOptionViewItem checkboxOpt = makeCheckboxStyleOption(opt, style);
        rect.adjust(0, checkboxOpt.rect.height() + 2, 0, 0);
    }

    rect.adjust(padding, padding, -padding, -padding);

    // Icon, centered horizontally near the top
    int icon_size = qMin(rect.width(), 48);
    if (!opt.icon.isNull() && icon_size > 0) {
        int x = rect.x() + (rect.width() - icon_size) / 2;
        int y = rect.y();
        opt.icon.paint(painter, x, y, icon_size, icon_size);
    }

    int text_y = rect.y() + icon_size + padding;
    int text_width = rect.width();

    int title_height = 0;
    {  // Title painting, centered below the icon
        auto title = index.data(UserDataTypes::TITLE).toString();

        painter->save();

        auto font = opt.font;
        if (isChecked) {
            font.setBold(true);
        }
        if (isInstalled) {
            title = tr("%1 [installed]").arg(title);
        }

        title_height = QFontMetrics(font).height();
        title = opt.fontMetrics.elidedText(title, opt.textElideMode, text_width);

        painter->setFont(font);
        painter->drawText(rect.x(), text_y, text_width, title_height, Qt::AlignHCenter | Qt::TextSingleLine, title);

        painter->restore();
    }

    {  // Description painting, below the title, up to two lines
        auto description = index.data(UserDataTypes::DESCRIPTION).toString().simplified();

        QTextLayout text_layout(description, opt.font);

        qreal height = 0;
        auto cut_text = viewItemTextLayout(text_layout, text_width, height);

        description = cut_text.first().second;
        auto num_lines = 1;

        int desc_y = text_y + title_height + 2;
        int desc_height = rect.bottom() - desc_y;

        if (cut_text.size() > 1 && desc_height >= 2 * opt.fontMetrics.height()) {
            if (cut_text.size() > 2) {
                description += opt.fontMetrics.elidedText(cut_text.at(1).second, opt.textElideMode, cut_text.at(1).first);
            } else {
                description += cut_text.at(1).second;
            }
            num_lines += 1;
        } else {
            description = opt.fontMetrics.elidedText(description, opt.textElideMode, cut_text.at(0).first);
        }

        painter->drawText(rect.x(), desc_y, text_width, num_lines * opt.fontMetrics.height(), Qt::AlignHCenter | Qt::TextWordWrap,
                          description);
    }

    painter->restore();
}

bool ProjectItemDelegate::editorEvent(QEvent* event,
                                      QAbstractItemModel* model,
                                      const QStyleOptionViewItem& option,
                                      const QModelIndex& index)
{
    if (!(event->type() == QEvent::MouseButtonRelease || event->type() == QEvent::MouseButtonPress ||
          event->type() == QEvent::MouseButtonDblClick))
        return false;

    auto mouseEvent = (QMouseEvent*)event;

    if (mouseEvent->button() != Qt::LeftButton)
        return false;

    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    const QStyle* style = opt.widget == nullptr ? QApplication::style() : opt.widget->style();

    const QStyleOptionViewItem checkboxOpt = makeCheckboxStyleOption(opt, style);

    if (!checkboxOpt.rect.contains(mouseEvent->pos().x(), mouseEvent->pos().y()))
        return false;

    // swallow other events
    // (prevents item being selected or double click action triggering)
    if (event->type() != QEvent::MouseButtonRelease)
        return true;

    emit checkboxClicked(index);
    return true;
}

QStyleOptionViewItem ProjectItemDelegate::makeCheckboxStyleOption(const QStyleOptionViewItem& opt, const QStyle* style) const
{
    QStyleOptionViewItem checkboxOpt = opt;

    checkboxOpt.state &= ~QStyle::State_HasFocus;

    if (checkboxOpt.checkState == Qt::Checked)
        checkboxOpt.state |= QStyle::State_On;
    else
        checkboxOpt.state |= QStyle::State_Off;

    QRect checkboxRect = style->subElementRect(QStyle::SE_ItemViewItemCheckIndicator, &checkboxOpt, opt.widget);
    // 5px is the typical top margin for image
    // we don't want the checkboxes to be all over the place :)
    checkboxOpt.rect = QRect(opt.rect.x() + 5, opt.rect.y() + 5, checkboxRect.width(), checkboxRect.height());

    return checkboxOpt;
}
