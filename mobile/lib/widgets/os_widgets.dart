import 'package:flutter/material.dart';
import '../models/os_models.dart';

/// الهوية البصرية المعتمدة لتطبيق ESP32 Mini OS
class OsPalette {
  static const primaryBlue = Color(0xFF1769E0);
  static const darkBlue = Color(0xFF104A9E);
  static const lightBlue = Color(0xFFEAF3FF);
  static const background = Color(0xFFF5F8FD);
  static const surface = Color(0xFFFFFFFF);
  static const textPrimary = Color(0xFF172B4D);
  static const textSecondary = Color(0xFF718096);
  static const successGreen = Color(0xFF16A36A);
  static const warningAmber = Color(0xFFF59E0B);
  static const errorRed = Color(0xFFE5484D);
  static const suspendedGrey = Color(0xFF64748B);
  static const borderSubtle = Color(0xFFDCE6F5);
}

class TaskStateVisuals {
  final Color color;
  final IconData icon;
  final String label;

  const TaskStateVisuals({
    required this.color,
    required this.icon,
    required this.label,
  });

  static TaskStateVisuals forState(OsTaskState state) {
    switch (state) {
      case OsTaskState.running:
        return const TaskStateVisuals(
          color: OsPalette.successGreen,
          icon: Icons.bolt_rounded,
          label: 'RUNNING',
        );
      case OsTaskState.ready:
        return const TaskStateVisuals(
          color: OsPalette.primaryBlue,
          icon: Icons.play_circle_outline_rounded,
          label: 'READY',
        );
      case OsTaskState.blocked:
        return const TaskStateVisuals(
          color: OsPalette.warningAmber,
          icon: Icons.hourglass_top_rounded,
          label: 'BLOCKED',
        );
      case OsTaskState.suspended:
        return const TaskStateVisuals(
          color: OsPalette.suspendedGrey,
          icon: Icons.pause_circle_filled_rounded,
          label: 'SUSPENDED',
        );
      case OsTaskState.deleted:
        return const TaskStateVisuals(
          color: OsPalette.errorRed,
          icon: Icons.delete_forever_rounded,
          label: 'DELETED',
        );
      case OsTaskState.unknown:
        return const TaskStateVisuals(
          color: OsPalette.suspendedGrey,
          icon: Icons.help_outline_rounded,
          label: 'UNKNOWN',
        );
    }
  }
}

/// مؤشر اتصال نابض يوضح حالة الربط (Mock / ESP32 متصل / غير متصل)
class ConnectionPulseBadge extends StatefulWidget {
  final bool isConnected;
  final String label;
  final VoidCallback? onTap;

  const ConnectionPulseBadge({
    super.key,
    required this.isConnected,
    required this.label,
    this.onTap,
  });

  @override
  State<ConnectionPulseBadge> createState() => _ConnectionPulseBadgeState();
}

class _ConnectionPulseBadgeState extends State<ConnectionPulseBadge>
    with SingleTickerProviderStateMixin {
  late final AnimationController _controller;

  @override
  void initState() {
    super.initState();
    _controller = AnimationController(
      vsync: this,
      duration: const Duration(milliseconds: 1400),
    )..repeat(reverse: true);
  }

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final color = widget.isConnected ? OsPalette.successGreen : OsPalette.errorRed;

    return InkWell(
      onTap: widget.onTap,
      borderRadius: BorderRadius.circular(24),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 12, vertical: 6),
        decoration: BoxDecoration(
          color: color.withValues(alpha: 0.10),
          borderRadius: BorderRadius.circular(24),
          border: Border.all(color: color.withValues(alpha: 0.35)),
        ),
        child: Row(
          mainAxisSize: MainAxisSize.min,
          children: [
            AnimatedBuilder(
              animation: _controller,
              builder: (context, child) {
                final scale = 0.8 + (_controller.value * 0.45);
                return Transform.scale(
                  scale: scale,
                  child: Container(
                    width: 9,
                    height: 9,
                    decoration: BoxDecoration(
                      color: color,
                      shape: BoxShape.circle,
                      boxShadow: [
                        BoxShadow(
                          color: color.withValues(alpha: 0.5 * _controller.value),
                          blurRadius: 8,
                          spreadRadius: 1.5,
                        ),
                      ],
                    ),
                  ),
                );
              },
            ),
            const SizedBox(width: 7),
            Text(
              widget.label,
              style: TextStyle(
                color: color,
                fontSize: 12,
                fontWeight: FontWeight.w700,
              ),
            ),
          ],
        ),
      ),
    );
  }
}

/// شارة حالة متحركة للمهمة
class AnimatedTaskStateBadge extends StatelessWidget {
  final OsTaskState state;

  const AnimatedTaskStateBadge({
    super.key,
    required this.state,
  });

  @override
  Widget build(BuildContext context) {
    final visual = TaskStateVisuals.forState(state);

    return AnimatedContainer(
      duration: const Duration(milliseconds: 280),
      curve: Curves.easeOutCubic,
      padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 5),
      decoration: BoxDecoration(
        color: visual.color.withValues(alpha: 0.12),
        borderRadius: BorderRadius.circular(20),
        border: Border.all(color: visual.color.withValues(alpha: 0.45)),
      ),
      child: AnimatedSwitcher(
        duration: const Duration(milliseconds: 220),
        transitionBuilder: (child, anim) => ScaleTransition(
          scale: anim,
          child: FadeTransition(opacity: anim, child: child),
        ),
        child: Row(
          key: ValueKey(visual.label),
          mainAxisSize: MainAxisSize.min,
          children: [
            Icon(visual.icon, size: 14, color: visual.color),
            const SizedBox(width: 5),
            Text(
              visual.label,
              style: TextStyle(
                color: visual.color,
                fontSize: 11,
                fontWeight: FontWeight.w800,
                letterSpacing: 0.4,
              ),
            ),
          ],
        ),
      ),
    );
  }
}

/// بطاقة إحصائية متحركة للأرقام والمؤشرات المعتمدة في العقد
class AnimatedStatCard extends StatefulWidget {
  final String title;
  final String subtitle;
  final int value;
  final String Function(int) formatter;
  final double progress;
  final Color accentColor;
  final IconData icon;
  final int staggerIndex;

  const AnimatedStatCard({
    super.key,
    required this.title,
    required this.subtitle,
    required this.value,
    required this.formatter,
    required this.progress,
    required this.accentColor,
    required this.icon,
    this.staggerIndex = 0,
  });

  @override
  State<AnimatedStatCard> createState() => _AnimatedStatCardState();
}

class _AnimatedStatCardState extends State<AnimatedStatCard>
    with SingleTickerProviderStateMixin {
  late final AnimationController _entryController;
  late final Animation<double> _fade;
  late final Animation<Offset> _slide;

  @override
  void initState() {
    super.initState();
    _entryController = AnimationController(
      vsync: this,
      duration: Duration(milliseconds: 360 + (widget.staggerIndex * 90)),
    );
    _fade = CurvedAnimation(parent: _entryController, curve: Curves.easeOut);
    _slide = Tween<Offset>(
      begin: const Offset(0, 0.16),
      end: Offset.zero,
    ).animate(CurvedAnimation(parent: _entryController, curve: Curves.easeOutCubic));
    _entryController.forward();
  }

  @override
  void dispose() {
    _entryController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return FadeTransition(
      opacity: _fade,
      child: SlideTransition(
        position: _slide,
        child: Container(
          padding: const EdgeInsets.all(14),
          decoration: BoxDecoration(
            color: OsPalette.surface,
            borderRadius: BorderRadius.circular(18),
            border: Border.all(color: OsPalette.borderSubtle),
            boxShadow: [
              BoxShadow(
                color: OsPalette.darkBlue.withValues(alpha: 0.05),
                blurRadius: 14,
                offset: const Offset(0, 6),
              ),
            ],
          ),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                children: [
                  Container(
                    padding: const EdgeInsets.all(8),
                    decoration: BoxDecoration(
                      color: widget.accentColor.withValues(alpha: 0.12),
                      borderRadius: BorderRadius.circular(12),
                    ),
                    child: Icon(widget.icon, size: 18, color: widget.accentColor),
                  ),
                  const SizedBox(width: 10),
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          widget.title,
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: const TextStyle(
                            color: OsPalette.textPrimary,
                            fontWeight: FontWeight.w700,
                            fontSize: 13,
                          ),
                        ),
                        Text(
                          widget.subtitle,
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis,
                          style: const TextStyle(
                            color: OsPalette.textSecondary,
                            fontSize: 11,
                          ),
                        ),
                      ],
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 12),
              TweenAnimationBuilder<double>(
                tween: Tween<double>(end: widget.value.toDouble()),
                duration: const Duration(milliseconds: 550),
                curve: Curves.easeOutCubic,
                builder: (context, val, child) {
                  return Text(
                    widget.formatter(val.round()),
                    style: const TextStyle(
                      color: OsPalette.textPrimary,
                      fontWeight: FontWeight.w800,
                      fontSize: 18,
                    ),
                  );
                },
              ),
              const SizedBox(height: 8),
              TweenAnimationBuilder<double>(
                tween: Tween<double>(end: widget.progress.clamp(0.0, 1.0)),
                duration: const Duration(milliseconds: 600),
                curve: Curves.easeInOutCubic,
                builder: (context, p, child) {
                  return ClipRRect(
                    borderRadius: BorderRadius.circular(8),
                    child: LinearProgressIndicator(
                      value: p,
                      minHeight: 6,
                      backgroundColor: widget.accentColor.withValues(alpha: 0.14),
                      valueColor: AlwaysStoppedAnimation<Color>(widget.accentColor),
                    ),
                  );
                },
              ),
            ],
          ),
        ),
      ),
    );
  }
}

/// بطاقة مهمة احترافية مع حركة دخول، Scale عند الضغط، وإجراءات Suspend/Resume/Priority/Delete
class AnimatedTaskCard extends StatefulWidget {
  final OsTaskInfo task;
  final int index;
  final VoidCallback onSuspend;
  final VoidCallback onResume;
  final VoidCallback onChangePriority;
  final VoidCallback onDelete;

  const AnimatedTaskCard({
    super.key,
    required this.task,
    required this.index,
    required this.onSuspend,
    required this.onResume,
    required this.onChangePriority,
    required this.onDelete,
  });

  @override
  State<AnimatedTaskCard> createState() => _AnimatedTaskCardState();
}

class _AnimatedTaskCardState extends State<AnimatedTaskCard>
    with SingleTickerProviderStateMixin {
  late final AnimationController _entryController;
  late final Animation<double> _fade;
  late final Animation<Offset> _slide;
  bool _pressed = false;

  @override
  void initState() {
    super.initState();
    _entryController = AnimationController(
      vsync: this,
      duration: Duration(milliseconds: 340 + (widget.index.clamp(0, 8) * 60)),
    );
    _fade = CurvedAnimation(parent: _entryController, curve: Curves.easeOut);
    _slide = Tween<Offset>(
      begin: const Offset(0, 0.14),
      end: Offset.zero,
    ).animate(CurvedAnimation(parent: _entryController, curve: Curves.easeOutCubic));
    _entryController.forward();
  }

  @override
  void dispose() {
    _entryController.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final isSuspended = widget.task.state == OsTaskState.suspended;

    return FadeTransition(
      opacity: _fade,
      child: SlideTransition(
        position: _slide,
        child: AnimatedScale(
          scale: _pressed ? 0.98 : 1.0,
          duration: const Duration(milliseconds: 120),
          child: Container(
            margin: const EdgeInsets.only(bottom: 12),
            padding: const EdgeInsets.all(14),
            decoration: BoxDecoration(
              color: OsPalette.surface,
              borderRadius: BorderRadius.circular(18),
              border: Border.all(color: OsPalette.borderSubtle),
              boxShadow: [
                BoxShadow(
                  color: OsPalette.darkBlue.withValues(alpha: 0.05),
                  blurRadius: 12,
                  offset: const Offset(0, 4),
                ),
              ],
            ),
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Row(
                  children: [
                    Expanded(
                      child: Text(
                        widget.task.name,
                        style: const TextStyle(
                          color: OsPalette.textPrimary,
                          fontSize: 16,
                          fontWeight: FontWeight.w800,
                        ),
                      ),
                    ),
                    AnimatedTaskStateBadge(state: widget.task.state),
                  ],
                ),
                const SizedBox(height: 10),
                Row(
                  children: [
                    _InfoTag(label: 'ID: ${widget.task.id}', icon: Icons.tag_rounded),
                    const SizedBox(width: 8),
                    AnimatedSwitcher(
                      duration: const Duration(milliseconds: 220),
                      transitionBuilder: (child, anim) =>
                          ScaleTransition(scale: anim, child: child),
                      child: _InfoTag(
                        key: ValueKey('p_${widget.task.id}_${widget.task.priority}'),
                        label: 'Priority: ${widget.task.priority}',
                        icon: Icons.low_priority_rounded,
                      ),
                    ),
                  ],
                ),
                const SizedBox(height: 12),
                const Divider(height: 1, color: OsPalette.borderSubtle),
                const SizedBox(height: 10),
                Wrap(
                  spacing: 8,
                  runSpacing: 8,
                  children: [
                    if (!isSuspended)
                      _ActionBtn(
                        label: 'Suspend',
                        icon: Icons.pause_rounded,
                        color: OsPalette.suspendedGrey,
                        onPressed: widget.onSuspend,
                        onPressStateChanged: (v) => setState(() => _pressed = v),
                      )
                    else
                      _ActionBtn(
                        label: 'Resume',
                        icon: Icons.play_arrow_rounded,
                        color: OsPalette.successGreen,
                        onPressed: widget.onResume,
                        onPressStateChanged: (v) => setState(() => _pressed = v),
                      ),
                    _ActionBtn(
                      label: 'Priority',
                      icon: Icons.tune_rounded,
                      color: OsPalette.primaryBlue,
                      onPressed: widget.onChangePriority,
                      onPressStateChanged: (v) => setState(() => _pressed = v),
                    ),
                    _ActionBtn(
                      label: 'Delete',
                      icon: Icons.delete_outline_rounded,
                      color: OsPalette.errorRed,
                      onPressed: widget.onDelete,
                      onPressStateChanged: (v) => setState(() => _pressed = v),
                    ),
                  ],
                ),
              ],
            ),
          ),
        ),
      ),
    );
  }
}

class _InfoTag extends StatelessWidget {
  final String label;
  final IconData icon;

  const _InfoTag({super.key, required this.label, required this.icon});

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 9, vertical: 4),
      decoration: BoxDecoration(
        color: OsPalette.lightBlue,
        borderRadius: BorderRadius.circular(8),
      ),
      child: Row(
        mainAxisSize: MainAxisSize.min,
        children: [
          Icon(icon, size: 13, color: OsPalette.darkBlue),
          const SizedBox(width: 4),
          Text(
            label,
            style: const TextStyle(
              color: OsPalette.darkBlue,
              fontSize: 12,
              fontWeight: FontWeight.w700,
            ),
          ),
        ],
      ),
    );
  }
}

class _ActionBtn extends StatelessWidget {
  final String label;
  final IconData icon;
  final Color color;
  final VoidCallback onPressed;
  final ValueChanged<bool> onPressStateChanged;

  const _ActionBtn({
    required this.label,
    required this.icon,
    required this.color,
    required this.onPressed,
    required this.onPressStateChanged,
  });

  @override
  Widget build(BuildContext context) {
    return GestureDetector(
      onTapDown: (_) => onPressStateChanged(true),
      onTapUp: (_) => onPressStateChanged(false),
      onTapCancel: () => onPressStateChanged(false),
      child: OutlinedButton.icon(
        onPressed: onPressed,
        icon: Icon(icon, size: 15, color: color),
        label: Text(
          label,
          style: TextStyle(color: color, fontSize: 12, fontWeight: FontWeight.w700),
        ),
        style: OutlinedButton.styleFrom(
          side: BorderSide(color: color.withValues(alpha: 0.35)),
          backgroundColor: color.withValues(alpha: 0.05),
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
          padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 6),
          visualDensity: VisualDensity.compact,
        ),
      ),
    );
  }
}

/// تأثير Shimmer أثناء تحميل البيانات
class ShimmerLoadingList extends StatefulWidget {
  final int itemCount;

  const ShimmerLoadingList({super.key, this.itemCount = 4});

  @override
  State<ShimmerLoadingList> createState() => _ShimmerLoadingListState();
}

class _ShimmerLoadingListState extends State<ShimmerLoadingList>
    with SingleTickerProviderStateMixin {
  late final AnimationController _controller;

  @override
  void initState() {
    super.initState();
    _controller = AnimationController(
      vsync: this,
      duration: const Duration(milliseconds: 1200),
    )..repeat();
  }

  @override
  void dispose() {
    _controller.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return AnimatedBuilder(
      animation: _controller,
      builder: (context, child) {
        final t = _controller.value;
        return ListView.builder(
          padding: const EdgeInsets.all(16),
          itemCount: widget.itemCount,
          itemBuilder: (context, index) {
            return Container(
              height: 106,
              margin: const EdgeInsets.only(bottom: 12),
              decoration: BoxDecoration(
                borderRadius: BorderRadius.circular(18),
                gradient: LinearGradient(
                  begin: Alignment(-1.0 + (t * 2.5), -0.3),
                  end: Alignment(0.5 + (t * 2.5), 0.3),
                  colors: const [
                    Color(0xFFEAF2FC),
                    Color(0xFFF7FAFF),
                    Color(0xFFEAF2FC),
                  ],
                ),
              ),
            );
          },
        );
      },
    );
  }
}