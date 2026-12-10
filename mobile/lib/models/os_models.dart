enum OsTaskState {
  running,
  ready,
  blocked,
  suspended,
  deleted,
  unknown;

  static OsTaskState fromApiString(String? value) {
    switch (value?.toUpperCase()) {
      case 'RUNNING':
      case 'OS_TASK_RUNNING':
        return OsTaskState.running;
      case 'READY':
      case 'OS_TASK_READY':
        return OsTaskState.ready;
      case 'BLOCKED':
      case 'OS_TASK_BLOCKED':
        return OsTaskState.blocked;
      case 'SUSPENDED':
      case 'OS_TASK_SUSPENDED':
        return OsTaskState.suspended;
      case 'DELETED':
      case 'OS_TASK_DELETED':
        return OsTaskState.deleted;
      default:
        return OsTaskState.unknown;
    }
  }

  String get apiValue => name.toUpperCase();
}

class OsTaskInfo {
  final int id;
  final String name;
  final int priority;
  final OsTaskState state;

  const OsTaskInfo({
    required this.id,
    required this.name,
    required this.priority,
    required this.state,
  });

  factory OsTaskInfo.fromJson(Map<String, dynamic> json) {
    return OsTaskInfo(
      id: (json['id'] as num).toInt(),
      name: json['name'] as String? ?? '',
      priority: (json['priority'] as num).toInt(),
      state: OsTaskState.fromApiString(json['state'] as String?),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'id': id,
      'name': name,
      'priority': priority,
      'state': state.apiValue,
    };
  }

  OsTaskInfo copyWith({
    int? id,
    String? name,
    int? priority,
    OsTaskState? state,
  }) {
    return OsTaskInfo(
      id: id ?? this.id,
      name: name ?? this.name,
      priority: priority ?? this.priority,
      state: state ?? this.state,
    );
  }
}

class OsCreateTaskResponse {
  final bool ok;
  final int id;
  final String message;

  const OsCreateTaskResponse({
    required this.ok,
    required this.id,
    required this.message,
  });

  factory OsCreateTaskResponse.fromJson(Map<String, dynamic> json) {
    return OsCreateTaskResponse(
      ok: json['ok'] as bool? ?? true,
      id: (json['id'] as num).toInt(),
      message: json['message'] as String? ?? 'Task created',
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'id': id,
      'message': message,
    };
  }
}

class OsSystemInfo {
  final bool ok;
  final int uptimeSeconds;
  final int freeHeapBytes;
  final int minimumFreeHeapBytes;
  final int taskCount;

  const OsSystemInfo({
    required this.ok,
    required this.uptimeSeconds,
    required this.freeHeapBytes,
    required this.minimumFreeHeapBytes,
    required this.taskCount,
  });

  factory OsSystemInfo.fromJson(Map<String, dynamic> json) {
    return OsSystemInfo(
      ok: json['ok'] as bool? ?? true,
      uptimeSeconds: (json['uptime_seconds'] as num).toInt(),
      freeHeapBytes: (json['free_heap_bytes'] as num).toInt(),
      minimumFreeHeapBytes: (json['minimum_free_heap_bytes'] as num).toInt(),
      taskCount: (json['task_count'] as num).toInt(),
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'uptime_seconds': uptimeSeconds,
      'free_heap_bytes': freeHeapBytes,
      'minimum_free_heap_bytes': minimumFreeHeapBytes,
      'task_count': taskCount,
    };
  }
}

class OsApiException implements Exception {
  final bool ok;
  final String error;
  final String message;
  final int? statusCode;

  const OsApiException({
    this.ok = false,
    required this.error,
    required this.message,
    this.statusCode,
  });

  factory OsApiException.fromJson(
    Map<String, dynamic> json, {
    int? statusCode,
  }) {
    return OsApiException(
      ok: json['ok'] as bool? ?? false,
      error: json['error'] as String? ?? 'INTERNAL_ERROR',
      message: json['message'] as String? ?? 'Unexpected error occurred',
      statusCode: statusCode,
    );
  }

  Map<String, dynamic> toJson() {
    return {
      'ok': ok,
      'error': error,
      'message': message,
    };
  }

  @override
  String toString() => '[$error] $message';
}