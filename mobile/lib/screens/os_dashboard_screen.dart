import 'dart:async';
import 'package:flutter/material.dart';
import '../models/os_models.dart';
import '../services/os_api_service.dart';
import '../widgets/os_widgets.dart';

class OsDashboardScreen extends StatefulWidget {
  final OsApiService apiService;
  final bool useMockByDefault;
  final String baseUrl;
  final ValueChanged<bool>? onToggleConnectionMode;
  final ValueChanged<String>? onUpdateBaseUrl;

  const OsDashboardScreen({
    super.key,
    required this.apiService,
    required this.useMockByDefault,
    required this.baseUrl,
    this.onToggleConnectionMode,
    this.onUpdateBaseUrl,
  });

  @override
  State<OsDashboardScreen> createState() => _OsDashboardScreenState();
}

class _OsDashboardScreenState extends State<OsDashboardScreen>
    with SingleTickerProviderStateMixin {
  static const Duration _pollInterval = Duration(seconds: 10);

  int _currentTab = 0;
  int _sessionId = 0;
  List<OsTaskInfo> _tasks = [];
  OsSystemInfo? _systemInfo;
  bool _isLoading = true;
  bool _isConnected = true;
  String? _errorBanner;
  DateTime? _lastDisconnectAlertAt;
  Timer? _pollTimer;
  late final AnimationController _appIntroController;

  @override
  void initState() {
    super.initState();
    _appIntroController = AnimationController(
      vsync: this,
      duration: const Duration(milliseconds: 500),
    )..forward();
    _startPollingForCurrentSession();
    _fetchData(initial: true, expectedSession: _sessionId);
  }

  void _startPollingForCurrentSession() {
    _pollTimer?.cancel();
    final activeSession = _sessionId;
    _pollTimer = Timer.periodic(_pollInterval, (_) {
      if (!mounted || activeSession != _sessionId) return;
      _fetchData(silent: true, expectedSession: activeSession);
    });
  }

  @override
  void didUpdateWidget(covariant OsDashboardScreen oldWidget) {
    super.didUpdateWidget(oldWidget);
    if (oldWidget.apiService != widget.apiService ||
        oldWidget.baseUrl != widget.baseUrl ||
        oldWidget.useMockByDefault != widget.useMockByDefault) {
      _sessionId++;
      _lastDisconnectAlertAt = null;
      setState(() {
        _errorBanner = null;
        _tasks = [];
        _systemInfo = null;
        _isConnected = true;
        _isLoading = true;
      });
      _startPollingForCurrentSession();
      _fetchData(initial: true, expectedSession: _sessionId);
    }
  }

  @override
  void dispose() {
    _pollTimer?.cancel();
    _appIntroController.dispose();
    super.dispose();
  }

  String _formatConnectionError(Object error) {
    if (error is TimeoutException) {
      return 'تعذر الوصول إلى ESP32 (${widget.baseUrl}) خلال المهلة المحددة. يُعاد الفحص كل 10 ثوانٍ أو بدّل إلى Mock.';
    }
    return 'تعذر الاتصال بـ ESP32 (${widget.baseUrl}): $error';
  }

  Future<void> _fetchData({
    bool initial = false,
    bool silent = false,
    int? expectedSession,
  }) async {
    final sessionAtStart = expectedSession ?? _sessionId;
    final isMockMode = widget.useMockByDefault;

    if (initial && mounted && sessionAtStart == _sessionId) {
      setState(() => _isLoading = true);
    }

    try {
      final results = await Future.wait([
        widget.apiService.getTasks(),
        widget.apiService.getSystemInfo(),
      ]);
      if (!mounted || sessionAtStart != _sessionId) return;
      if (!isMockMode && widget.useMockByDefault) return;

      _lastDisconnectAlertAt = null;
      setState(() {
        _tasks = results[0] as List<OsTaskInfo>;
        _systemInfo = results[1] as OsSystemInfo;
        _isConnected = true;
        _errorBanner = null;
        _isLoading = false;
      });
    } on OsApiException catch (e) {
      if (!mounted || sessionAtStart != _sessionId) return;
      if (!isMockMode && widget.useMockByDefault) return;

      final now = DateTime.now();
      final shouldShowAlert = !silent ||
          _lastDisconnectAlertAt == null ||
          now.difference(_lastDisconnectAlertAt!) >= _pollInterval;
      if (shouldShowAlert) {
        _lastDisconnectAlertAt = now;
      }

      setState(() {
        _isConnected = false;
        _isLoading = false;
        if (shouldShowAlert) {
          _errorBanner = '[${e.error}] ${e.message}';
        }
      });
    } catch (e) {
      if (!mounted || sessionAtStart != _sessionId) return;
      if (!isMockMode && widget.useMockByDefault) return;

      final now = DateTime.now();
      final shouldShowAlert = !silent ||
          _lastDisconnectAlertAt == null ||
          now.difference(_lastDisconnectAlertAt!) >= _pollInterval;
      if (shouldShowAlert) {
        _lastDisconnectAlertAt = now;
      }

      setState(() {
        _isConnected = false;
        _isLoading = false;
        if (shouldShowAlert) {
          _errorBanner = _formatConnectionError(e);
        }
      });
    }
  }

  Future<bool> _confirmAction({
    required String title,
    required String message,
    required String confirmLabel,
    Color confirmColor = OsPalette.primaryBlue,
  }) async {
    final result = await showGeneralDialog<bool>(
      context: context,
      barrierDismissible: true,
      barrierLabel: 'Confirm',
      transitionDuration: const Duration(milliseconds: 240),
      pageBuilder: (ctx, _, _) {
        return Center(
          child: Material(
            color: Colors.transparent,
            child: Container(
              margin: const EdgeInsets.symmetric(horizontal: 24),
              padding: const EdgeInsets.all(20),
              decoration: BoxDecoration(
                color: OsPalette.surface,
                borderRadius: BorderRadius.circular(20),
                border: Border.all(color: OsPalette.borderSubtle),
              ),
              child: Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    title,
                    style: const TextStyle(
                      color: OsPalette.textPrimary,
                      fontSize: 17,
                      fontWeight: FontWeight.w800,
                    ),
                  ),
                  const SizedBox(height: 8),
                  Text(
                    message,
                    style: const TextStyle(
                      color: OsPalette.textSecondary,
                      fontSize: 13.5,
                    ),
                  ),
                  const SizedBox(height: 18),
                  Row(
                    mainAxisAlignment: MainAxisAlignment.end,
                    children: [
                      TextButton(
                        onPressed: () => Navigator.pop(ctx, false),
                        child: const Text('Cancel'),
                      ),
                      const SizedBox(width: 8),
                      FilledButton(
                        style: FilledButton.styleFrom(backgroundColor: confirmColor),
                        onPressed: () => Navigator.pop(ctx, true),
                        child: Text(confirmLabel),
                      ),
                    ],
                  ),
                ],
              ),
            ),
          ),
        );
      },
      transitionBuilder: (ctx, anim, _, child) {
        return ScaleTransition(
          scale: CurvedAnimation(parent: anim, curve: Curves.easeOutBack),
          child: FadeTransition(opacity: anim, child: child),
        );
      },
    );
    return result ?? false;
  }

  Future<void> _runTaskOperation(
    Future<void> Function() op, {
    required String doneMsg,
  }) async {
    final sessionAtStart = _sessionId;
    try {
      await op();
      if (!mounted || sessionAtStart != _sessionId) return;
      ScaffoldMessenger.of(context).clearSnackBars();
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(
          behavior: SnackBarBehavior.floating,
          backgroundColor: OsPalette.darkBlue,
          content: Text(doneMsg),
        ),
      );
      await _fetchData(silent: true, expectedSession: sessionAtStart);
    } on OsApiException catch (e) {
      if (!mounted || sessionAtStart != _sessionId) return;
      setState(() {
        _errorBanner = '[${e.error}] ${e.message}';
      });
    } catch (e) {
      if (!mounted || sessionAtStart != _sessionId) return;
      setState(() {
        _errorBanner = _formatConnectionError(e);
      });
    }
  }

  Future<void> _openCreateTaskModal() async {
    final nameCtrl = TextEditingController();
    double priority = 3;

    final confirmed = await showModalBottomSheet<bool>(
      context: context,
      isScrollControlled: true,
      backgroundColor: OsPalette.surface,
      shape: const RoundedRectangleBorder(
        borderRadius: BorderRadius.vertical(top: Radius.circular(24)),
      ),
      builder: (ctx) {
        return StatefulBuilder(
          builder: (ctx, setModalState) {
            return Padding(
              padding: EdgeInsets.fromLTRB(
                20,
                20,
                20,
                MediaQuery.of(ctx).viewInsets.bottom + 24,
              ),
              child: Column(
                mainAxisSize: MainAxisSize.min,
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'Create New Task',
                    style: TextStyle(
                      color: OsPalette.textPrimary,
                      fontSize: 18,
                      fontWeight: FontWeight.w800,
                    ),
                  ),
                  const SizedBox(height: 14),
                  TextField(
                    controller: nameCtrl,
                    autofocus: true,
                    decoration: InputDecoration(
                      labelText: 'Task Name',
                      hintText: 'e.g. Sensor_Worker',
                      filled: true,
                      fillColor: OsPalette.background,
                      border: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(14),
                        borderSide: BorderSide.none,
                      ),
                    ),
                  ),
                  const SizedBox(height: 16),
                  Text(
                    'Priority: ${priority.round()}',
                    style: const TextStyle(
                      color: OsPalette.textPrimary,
                      fontWeight: FontWeight.w700,
                    ),
                  ),
                  Slider(
                    value: priority,
                    min: 0,
                    max: 10,
                    divisions: 10,
                    activeColor: OsPalette.primaryBlue,
                    label: priority.round().toString(),
                    onChanged: (v) => setModalState(() => priority = v),
                  ),
                  const SizedBox(height: 10),
                  Row(
                    children: [
                      Expanded(
                        child: OutlinedButton(
                          onPressed: () => Navigator.pop(ctx, false),
                          child: const Text('Cancel'),
                        ),
                      ),
                      const SizedBox(width: 12),
                      Expanded(
                        child: FilledButton(
                          style: FilledButton.styleFrom(
                            backgroundColor: OsPalette.primaryBlue,
                          ),
                          onPressed: () => Navigator.pop(ctx, true),
                          child: const Text('Create'),
                        ),
                      ),
                    ],
                  ),
                ],
              ),
            );
          },
        );
      },
    );

    if (confirmed == true) {
      await _runTaskOperation(
        () async {
          final res = await widget.apiService.createTask(
            name: nameCtrl.text,
            priority: priority.round(),
          );
          if (!res.ok) {
            throw OsApiException(error: 'CREATE_FAILED', message: res.message);
          }
        },
        doneMsg: 'Task created',
      );
    }
  }

  Future<void> _openPriorityModal(OsTaskInfo task) async {
    double val = task.priority.clamp(0, 10).toDouble();
    final ok = await showDialog<bool>(
      context: context,
      builder: (ctx) => StatefulBuilder(
        builder: (ctx, setDialogState) => AlertDialog(
          backgroundColor: OsPalette.surface,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
          title: Text('Change Priority • ${task.name}'),
          content: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              Text(
                'Priority: ${val.round()}',
                style: const TextStyle(fontSize: 16, fontWeight: FontWeight.w800),
              ),
              Slider(
                value: val,
                min: 0,
                max: 10,
                divisions: 10,
                activeColor: OsPalette.primaryBlue,
                onChanged: (v) => setDialogState(() => val = v),
              ),
            ],
          ),
          actions: [
            TextButton(onPressed: () => Navigator.pop(ctx, false), child: const Text('Cancel')),
            FilledButton(
              style: FilledButton.styleFrom(backgroundColor: OsPalette.primaryBlue),
              onPressed: () => Navigator.pop(ctx, true),
              child: const Text('Save'),
            ),
          ],
        ),
      ),
    );

    if (ok == true) {
      await _runTaskOperation(
        () => widget.apiService.updateTaskPriority(task.id, val.round()),
        doneMsg: 'Updated ${task.name} priority',
      );
    }
  }

  Future<void> _openConnectionSheet() async {
    final urlCtrl = TextEditingController(text: widget.baseUrl);
    bool useMock = widget.useMockByDefault;

    await showDialog<void>(
      context: context,
      builder: (ctx) => StatefulBuilder(
        builder: (ctx, setDialogState) => AlertDialog(
          backgroundColor: OsPalette.surface,
          shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(20)),
          title: const Text('ESP32 Connection'),
          content: Column(
            mainAxisSize: MainAxisSize.min,
            children: [
              SwitchListTile(
                activeThumbColor: OsPalette.primaryBlue,
                title: const Text('Mock Simulator'),
                subtitle: const Text('OFF = Real ESP32 HTTP API'),
                value: useMock,
                onChanged: (v) => setDialogState(() => useMock = v),
              ),
              if (!useMock) ...[
                const SizedBox(height: 10),
                TextField(
                  controller: urlCtrl,
                  decoration: const InputDecoration(
                    labelText: 'Base URL',
                    hintText: 'http://192.168.4.1',
                    border: OutlineInputBorder(),
                  ),
                ),
              ],
            ],
          ),
          actions: [
            TextButton(onPressed: () => Navigator.pop(ctx), child: const Text('Close')),
            FilledButton(
              style: FilledButton.styleFrom(backgroundColor: OsPalette.primaryBlue),
              onPressed: () {
                widget.onUpdateBaseUrl?.call(urlCtrl.text.trim());
                widget.onToggleConnectionMode?.call(useMock);
                Navigator.pop(ctx);
              },
              child: const Text('Apply'),
            ),
          ],
        ),
      ),
    );
  }

  String _formatBytes(int bytes) {
    if (bytes >= 1024) return '${(bytes / 1024).toStringAsFixed(1)} KB';
    return '$bytes B';
  }

  String _formatUptime(int seconds) {
    final h = seconds ~/ 3600;
    final m = (seconds % 3600) ~/ 60;
    final s = seconds % 60;
    return h > 0 ? '${h}h ${m}m ${s}s' : '${m}m ${s}s';
  }

  Widget _buildDashboardTab() {
    final sys = _systemInfo;
    const maxHeap = 327680;
    final freeHeap = sys?.freeHeapBytes ?? 0;
    final minHeap = sys?.minimumFreeHeapBytes ?? 0;
    final uptime = sys?.uptimeSeconds ?? 0;
    final taskCount = sys?.taskCount ?? _tasks.length;

    return RefreshIndicator(
      color: OsPalette.primaryBlue,
      onRefresh: () => _fetchData(expectedSession: _sessionId),
      child: ListView(
        padding: const EdgeInsets.fromLTRB(16, 12, 16, 24),
        children: [
          Row(
            children: [
              Expanded(
                child: AnimatedStatCard(
                  staggerIndex: 0,
                  title: 'Free Heap',
                  subtitle: 'Available RAM',
                  value: freeHeap,
                  formatter: _formatBytes,
                  progress: freeHeap / maxHeap,
                  accentColor: OsPalette.primaryBlue,
                  icon: Icons.memory_rounded,
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: AnimatedStatCard(
                  staggerIndex: 1,
                  title: 'Min Free Heap',
                  subtitle: 'Lowest watermark',
                  value: minHeap,
                  formatter: _formatBytes,
                  progress: minHeap / maxHeap,
                  accentColor: OsPalette.darkBlue,
                  icon: Icons.shield_outlined,
                ),
              ),
            ],
          ),
          const SizedBox(height: 12),
          Row(
            children: [
              Expanded(
                child: AnimatedStatCard(
                  staggerIndex: 2,
                  title: 'Uptime',
                  subtitle: 'System running time',
                  value: uptime,
                  formatter: _formatUptime,
                  progress: ((uptime % 3600) / 3600).clamp(0.05, 1.0),
                  accentColor: OsPalette.successGreen,
                  icon: Icons.timer_rounded,
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: AnimatedStatCard(
                  staggerIndex: 3,
                  title: 'Task Count',
                  subtitle: 'Active OS tasks',
                  value: taskCount,
                  formatter: (v) => '$v Tasks',
                  progress: (taskCount / 16).clamp(0.1, 1.0),
                  accentColor: OsPalette.warningAmber,
                  icon: Icons.layers_rounded,
                ),
              ),
            ],
          ),
          const SizedBox(height: 18),
          Row(
            children: [
              Expanded(
                child: FilledButton.icon(
                  style: FilledButton.styleFrom(
                    backgroundColor: OsPalette.primaryBlue,
                    padding: const EdgeInsets.symmetric(vertical: 12),
                    shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(14)),
                  ),
                  onPressed: () => setState(() => _currentTab = 1),
                  icon: const Icon(Icons.task_alt_rounded),
                  label: const Text('Task Manager'),
                ),
              ),
              const SizedBox(width: 10),
              Expanded(
                child: OutlinedButton.icon(
                  style: OutlinedButton.styleFrom(
                    foregroundColor: OsPalette.darkBlue,
                    side: const BorderSide(color: OsPalette.borderSubtle),
                    backgroundColor: OsPalette.surface,
                    padding: const EdgeInsets.symmetric(vertical: 12),
                    shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(14)),
                  ),
                  onPressed: () => setState(() => _currentTab = 2),
                  icon: const Icon(Icons.info_outline_rounded),
                  label: const Text('System Info'),
                ),
              ),
            ],
          ),
          const SizedBox(height: 20),
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              const Text(
                'Recent Tasks',
                style: TextStyle(
                  color: OsPalette.textPrimary,
                  fontSize: 17,
                  fontWeight: FontWeight.w800,
                ),
              ),
              TextButton(
                onPressed: () => setState(() => _currentTab = 1),
                child: const Text('View All'),
              ),
            ],
          ),
          ...List.generate(_tasks.take(3).length, (i) {
            final t = _tasks[i];
            return Container(
              margin: const EdgeInsets.only(bottom: 10),
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: OsPalette.surface,
                borderRadius: BorderRadius.circular(16),
                border: Border.all(color: OsPalette.borderSubtle),
              ),
              child: Row(
                children: [
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text(
                          t.name,
                          style: const TextStyle(
                            color: OsPalette.textPrimary,
                            fontWeight: FontWeight.w700,
                            fontSize: 15,
                          ),
                        ),
                        const SizedBox(height: 3),
                        Text(
                          'ID: ${t.id} • Priority: ${t.priority}',
                          style: const TextStyle(
                            color: OsPalette.textSecondary,
                            fontSize: 12,
                          ),
                        ),
                      ],
                    ),
                  ),
                  AnimatedTaskStateBadge(state: t.state),
                ],
              ),
            );
          }),
        ],
      ),
    );
  }

  Widget _buildTasksTab() {
    if (_tasks.isEmpty) {
      return const Center(
        child: Text(
          'No tasks available.',
          style: TextStyle(color: OsPalette.textSecondary),
        ),
      );
    }

    return RefreshIndicator(
      color: OsPalette.primaryBlue,
      onRefresh: () => _fetchData(expectedSession: _sessionId),
      child: ListView.builder(
        padding: const EdgeInsets.fromLTRB(16, 12, 16, 96),
        itemCount: _tasks.length,
        itemBuilder: (context, index) {
          final task = _tasks[index];
          return AnimatedTaskCard(
            key: ValueKey('task_${task.id}'),
            task: task,
            index: index,
            onSuspend: () async {
              final ok = await _confirmAction(
                title: 'Suspend Task',
                message: 'Suspend "${task.name}" (ID: ${task.id})?',
                confirmLabel: 'Suspend',
                confirmColor: OsPalette.suspendedGrey,
              );
              if (ok) {
                await _runTaskOperation(
                  () => widget.apiService.suspendTask(task.id),
                  doneMsg: 'Suspended ${task.name}',
                );
              }
            },
            onResume: () => _runTaskOperation(
              () => widget.apiService.resumeTask(task.id),
              doneMsg: 'Resumed ${task.name}',
            ),
            onChangePriority: () => _openPriorityModal(task),
            onDelete: () async {
              final ok = await _confirmAction(
                title: 'Delete Task',
                message: 'Are you sure you want to delete "${task.name}" (ID: ${task.id})?',
                confirmLabel: 'Delete',
                confirmColor: OsPalette.errorRed,
              );
              if (ok) {
                await _runTaskOperation(
                  () => widget.apiService.deleteTask(task.id),
                  doneMsg: 'Deleted ${task.name}',
                );
              }
            },
          );
        },
      ),
    );
  }

  Widget _buildSystemTab() {
    final sys = _systemInfo;
    const maxHeap = 327680;
    final freeHeap = sys?.freeHeapBytes ?? 0;
    final minHeap = sys?.minimumFreeHeapBytes ?? 0;
    final uptime = sys?.uptimeSeconds ?? 0;
    final taskCount = sys?.taskCount ?? _tasks.length;

    return RefreshIndicator(
      color: OsPalette.primaryBlue,
      onRefresh: () => _fetchData(expectedSession: _sessionId),
      child: ListView(
        padding: const EdgeInsets.fromLTRB(16, 12, 16, 24),
        children: [
          AnimatedStatCard(
            staggerIndex: 0,
            title: 'Uptime',
            subtitle: 'uptime_seconds',
            value: uptime,
            formatter: _formatUptime,
            progress: ((uptime % 3600) / 3600).clamp(0.05, 1.0),
            accentColor: OsPalette.primaryBlue,
            icon: Icons.schedule_rounded,
          ),
          const SizedBox(height: 12),
          AnimatedStatCard(
            staggerIndex: 1,
            title: 'Free Heap Bytes',
            subtitle: 'free_heap_bytes',
            value: freeHeap,
            formatter: (v) => '$v B (${_formatBytes(v)})',
            progress: freeHeap / maxHeap,
            accentColor: OsPalette.successGreen,
            icon: Icons.memory_rounded,
          ),
          const SizedBox(height: 12),
          AnimatedStatCard(
            staggerIndex: 2,
            title: 'Minimum Free Heap Bytes',
            subtitle: 'minimum_free_heap_bytes',
            value: minHeap,
            formatter: (v) => '$v B (${_formatBytes(v)})',
            progress: minHeap / maxHeap,
            accentColor: OsPalette.darkBlue,
            icon: Icons.analytics_outlined,
          ),
          const SizedBox(height: 12),
          AnimatedStatCard(
            staggerIndex: 3,
            title: 'Task Count',
            subtitle: 'task_count',
            value: taskCount,
            formatter: (v) => '$v',
            progress: (taskCount / 16).clamp(0.1, 1.0),
            accentColor: OsPalette.warningAmber,
            icon: Icons.format_list_numbered_rounded,
          ),
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final statusLabel = widget.useMockByDefault
        ? 'Mock Ready'
        : (_isConnected ? 'ESP32 Connected' : 'Disconnected');

    return FadeTransition(
      opacity: CurvedAnimation(parent: _appIntroController, curve: Curves.easeOut),
      child: Scaffold(
        backgroundColor: OsPalette.background,
        appBar: AppBar(
          backgroundColor: OsPalette.surface,
          surfaceTintColor: OsPalette.surface,
          elevation: 0,
          title: Row(
            children: [
              Container(
                padding: const EdgeInsets.all(8),
                decoration: BoxDecoration(
                  color: OsPalette.lightBlue,
                  borderRadius: BorderRadius.circular(12),
                ),
                child: const Icon(
                  Icons.developer_board_rounded,
                  color: OsPalette.primaryBlue,
                  size: 20,
                ),
              ),
              const SizedBox(width: 10),
              const Expanded(
                child: Text(
                  'ESP32 Mini OS',
                  maxLines: 1,
                  overflow: TextOverflow.ellipsis,
                  style: TextStyle(
                    color: OsPalette.textPrimary,
                    fontWeight: FontWeight.w800,
                    fontSize: 18,
                  ),
                ),
              ),
            ],
          ),
          actions: [
            ConnectionPulseBadge(
              isConnected: widget.useMockByDefault ? true : _isConnected,
              label: statusLabel,
              onTap: _openConnectionSheet,
            ),
            IconButton(
              tooltip: 'Refresh',
              icon: const Icon(Icons.refresh_rounded, color: OsPalette.darkBlue),
              onPressed: () => _fetchData(expectedSession: _sessionId),
            ),
          ],
        ),
        floatingActionButton: _currentTab == 1
            ? FloatingActionButton.extended(
                backgroundColor: OsPalette.primaryBlue,
                foregroundColor: OsPalette.surface,
                onPressed: _openCreateTaskModal,
                icon: const Icon(Icons.add_rounded),
                label: const Text('New Task'),
              )
            : null,
        body: Column(
          children: [
            if (_errorBanner != null)
              Container(
                width: double.infinity,
                margin: const EdgeInsets.fromLTRB(16, 10, 16, 0),
                padding: const EdgeInsets.symmetric(horizontal: 14, vertical: 10),
                decoration: BoxDecoration(
                  color: OsPalette.errorRed.withValues(alpha: 0.1),
                  borderRadius: BorderRadius.circular(14),
                  border: Border.all(color: OsPalette.errorRed.withValues(alpha: 0.35)),
                ),
                child: Row(
                  children: [
                    const Icon(Icons.error_outline, color: OsPalette.errorRed, size: 18),
                    const SizedBox(width: 8),
                    Expanded(
                      child: Text(
                        _errorBanner!,
                        style: const TextStyle(
                          color: OsPalette.errorRed,
                          fontSize: 12.5,
                          fontWeight: FontWeight.w700,
                        ),
                      ),
                    ),
                    IconButton(
                      visualDensity: VisualDensity.compact,
                      icon: const Icon(Icons.close, size: 16, color: OsPalette.errorRed),
                      onPressed: () => setState(() => _errorBanner = null),
                    ),
                  ],
                ),
              ),
            Expanded(
              child: _isLoading
                  ? const ShimmerLoadingList()
                  : AnimatedSwitcher(
                      duration: const Duration(milliseconds: 260),
                      transitionBuilder: (child, anim) {
                        return FadeTransition(
                          opacity: anim,
                          child: SlideTransition(
                            position: Tween<Offset>(
                              begin: const Offset(0.03, 0),
                              end: Offset.zero,
                            ).animate(anim),
                            child: child,
                          ),
                        );
                      },
                      child: KeyedSubtree(
                        key: ValueKey('tab_$_currentTab'),
                        child: _currentTab == 0
                            ? _buildDashboardTab()
                            : (_currentTab == 1 ? _buildTasksTab() : _buildSystemTab()),
                      ),
                    ),
            ),
          ],
        ),
        bottomNavigationBar: NavigationBar(
          selectedIndex: _currentTab,
          backgroundColor: OsPalette.surface,
          indicatorColor: OsPalette.lightBlue,
          onDestinationSelected: (idx) => setState(() => _currentTab = idx),
          destinations: const [
            NavigationDestination(
              icon: Icon(Icons.dashboard_outlined),
              selectedIcon: Icon(Icons.dashboard_rounded, color: OsPalette.primaryBlue),
              label: 'Dashboard',
            ),
            NavigationDestination(
              icon: Icon(Icons.checklist_rtl_outlined),
              selectedIcon: Icon(Icons.checklist_rtl_rounded, color: OsPalette.primaryBlue),
              label: 'Tasks',
            ),
            NavigationDestination(
              icon: Icon(Icons.memory_outlined),
              selectedIcon: Icon(Icons.memory_rounded, color: OsPalette.primaryBlue),
              label: 'System',
            ),
          ],
        ),
      ),
    );
  }
}