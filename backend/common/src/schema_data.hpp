// Generated schema bytes, used by the bounded validator.
#pragma once
inline constexpr char qq_schema_bytes[] = R"qqschema({
  "$schema": "https://json-schema.org/draft/2020-12/schema",
  "$id": "urn:qq-cognition:v1",
  "$defs": {
    "Id": {
      "type": "string",
      "minLength": 1,
      "maxLength": 192,
      "pattern": "^[A-Za-z0-9:_./-]+$"
    },
    "Revision": {
      "type": "string",
      "pattern": "^(0|[1-9][0-9]{0,19})$",
      "maxLength": 20,
      "format": "uint64"
    },
    "Instant": {
      "type": "string",
      "format": "date-time",
      "pattern": "Z$"
    },
    "MemoryKind": {
      "type": "string",
      "enum": [
        "raw_event",
        "episode",
        "attributed_fact",
        "relationship_belief",
        "procedure",
        "commitment",
        "reflection",
        "unresolved_question"
      ]
    },
    "AttentionTier": {
      "type": "string",
      "enum": [
        "resident",
        "active",
        "archive"
      ]
    },
    "MemoryStatus": {
      "type": "string",
      "enum": [
        "candidate",
        "supported",
        "disputed",
        "superseded",
        "expired",
        "deleted"
      ]
    },
    "MemoryUse": {
      "type": "string",
      "enum": [
        "recall",
        "generation",
        "relationship",
        "consolidation",
        "evaluation"
      ]
    },
    "Error": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "code": {
          "type": "string",
          "minLength": 1,
          "maxLength": 64
        },
        "message": {
          "type": "string",
          "minLength": 0,
          "maxLength": 512
        },
        "retryable": {
          "type": "boolean"
        },
        "current_revision": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "code",
        "message",
        "retryable"
      ]
    },
    "ApiError": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "request_id",
        "error"
      ]
    },
    "Scope": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "account_id": {
          "$ref": "#/$defs/Id"
        },
        "scene_id": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "account_id",
        "scene_id"
      ],
      "format": "qq-scope"
    },
    "EvidenceRef": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "kind": {
          "type": "string",
          "enum": [
            "event",
            "memory",
            "operator_event"
          ]
        },
        "id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "kind",
        "id",
        "revision"
      ]
    },
    "Restriction": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "allowed_audiences": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 128,
          "uniqueItems": true
        },
        "allowed_uses": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MemoryUse"
          },
          "minItems": 1,
          "maxItems": 5,
          "uniqueItems": true
        }
      },
      "required": [
        "allowed_audiences",
        "allowed_uses"
      ]
    },
    "AuthContext": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "principal_id": {
          "$ref": "#/$defs/Id"
        },
        "role": {
          "type": "string",
          "enum": [
            "viewer",
            "operator",
            "admin"
          ]
        },
        "allowed_scenes": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 1024,
          "uniqueItems": true
        },
        "policy_revision": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "principal_id",
        "role",
        "allowed_scenes",
        "policy_revision"
      ]
    },
    "OwnerLease": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "instance_id": {
          "$ref": "#/$defs/Id"
        },
        "fence": {
          "$ref": "#/$defs/Revision"
        },
        "expires_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "instance_id",
        "fence",
        "expires_at"
      ]
    },
    "CommandContext": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "owner": {
          "$ref": "#/$defs/OwnerLease"
        },
        "auth": {
          "$ref": "#/$defs/AuthContext"
        },
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "idempotency_key": {
          "$ref": "#/$defs/Id"
        },
        "fingerprint": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "owner",
        "auth",
        "request_id",
        "idempotency_key",
        "fingerprint",
        "deadline_at"
      ]
    },
    "Segment": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "text",
            "mention",
            "image",
            "reply",
            "unsupported"
          ]
        },
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 2000
        },
        "target_id": {
          "$ref": "#/$defs/Id"
        },
        "media_ref": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "type",
        "text"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "type": {
                "const": "text"
              }
            }
          },
          "then": {
            "properties": {
              "text": {
                "minLength": 1
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "type": {
                "enum": [
                  "mention",
                  "reply"
                ]
              }
            }
          },
          "then": {
            "required": [
              "target_id"
            ]
          }
        },
        {
          "if": {
            "properties": {
              "type": {
                "const": "image"
              }
            }
          },
          "then": {
            "required": [
              "media_ref"
            ]
          }
        }
      ]
    },
    "IngressEvent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "event_id": {
          "$ref": "#/$defs/Id"
        },
        "event_kind": {
          "type": "string",
          "enum": [
            "message",
            "message_recalled",
            "unsupported"
          ]
        },
        "platform": {
          "type": "string",
          "enum": [
            "onebot11",
            "operator",
            "fixture"
          ]
        },
        "account_id": {
          "$ref": "#/$defs/Id"
        },
        "transport_id": {
          "$ref": "#/$defs/Id"
        },
        "identity_strength": {
          "type": "string",
          "enum": [
            "strong",
            "weak"
          ]
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "scene_kind": {
          "type": "string",
          "enum": [
            "private",
            "group"
          ]
        },
        "author_id": {
          "$ref": "#/$defs/Id"
        },
        "occurred_at": {
          "$ref": "#/$defs/Instant"
        },
        "received_at": {
          "$ref": "#/$defs/Instant"
        },
        "segments": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Segment"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "payload_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "reply_to": {
          "$ref": "#/$defs/Id"
        },
        "retracts": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "event_id",
        "event_kind",
        "platform",
        "account_id",
        "transport_id",
        "identity_strength",
        "scope",
        "scene_kind",
        "author_id",
        "occurred_at",
        "received_at",
        "segments",
        "payload_sha256"
      ]
    },
    "NormalizedEvent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "event_id": {
          "$ref": "#/$defs/Id"
        },
        "event_kind": {
          "type": "string",
          "enum": [
            "message",
            "message_recalled",
            "unsupported"
          ]
        },
        "platform": {
          "type": "string",
          "enum": [
            "onebot11",
            "operator",
            "fixture"
          ]
        },
        "account_id": {
          "$ref": "#/$defs/Id"
        },
        "transport_id": {
          "$ref": "#/$defs/Id"
        },
        "identity_strength": {
          "type": "string",
          "enum": [
            "strong",
            "weak"
          ]
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "scene_kind": {
          "type": "string",
          "enum": [
            "private",
            "group"
          ]
        },
        "author_id": {
          "$ref": "#/$defs/Id"
        },
        "occurred_at": {
          "$ref": "#/$defs/Instant"
        },
        "received_at": {
          "$ref": "#/$defs/Instant"
        },
        "segments": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Segment"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "payload_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "reply_to": {
          "$ref": "#/$defs/Id"
        },
        "retracts": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "sequence": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "event_id",
        "event_kind",
        "platform",
        "account_id",
        "transport_id",
        "identity_strength",
        "scope",
        "scene_kind",
        "author_id",
        "occurred_at",
        "received_at",
        "segments",
        "payload_sha256",
        "revision",
        "sequence"
      ]
    },
    "PlatformIdentity": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "platform": {
          "type": "string",
          "minLength": 1,
          "maxLength": 32
        },
        "account_id": {
          "$ref": "#/$defs/Id"
        },
        "user_id": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "platform",
        "account_id",
        "user_id"
      ]
    },
    "Person": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "person_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "platform_identities": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/PlatformIdentity"
          },
          "minItems": 0,
          "maxItems": 128
        }
      },
      "required": [
        "person_id",
        "revision",
        "platform_identities"
      ]
    },
    "Budget": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "max_model_calls": {
          "type": "integer",
          "minimum": 0,
          "maximum": 16
        },
        "max_input_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 65536
        },
        "max_output_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 16384
        },
        "max_tool_attempts": {
          "type": "integer",
          "minimum": 0,
          "maximum": 8
        },
        "max_children": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4
        },
        "max_depth": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "max_wall_ms": {
          "type": "integer",
          "minimum": 1,
          "maximum": 120000
        }
      },
      "required": [
        "max_model_calls",
        "max_input_tokens",
        "max_output_tokens",
        "max_tool_attempts",
        "max_children",
        "max_depth",
        "max_wall_ms"
      ]
    },
    "ScenePolicy": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "proactive_paused": {
          "type": "boolean"
        },
        "min_speak_interval_ms": {
          "type": "integer",
          "minimum": 0,
          "maximum": 3600000
        },
        "foreground": {
          "$ref": "#/$defs/Budget"
        },
        "deep": {
          "$ref": "#/$defs/Budget"
        },
        "background": {
          "$ref": "#/$defs/Budget"
        }
      },
      "required": [
        "revision",
        "proactive_paused",
        "min_speak_interval_ms",
        "foreground",
        "deep",
        "background"
      ]
    },
    "ScenePolicyPatch": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "proactive_paused": {
          "type": "boolean"
        },
        "min_speak_interval_ms": {
          "type": "integer",
          "minimum": 0,
          "maximum": 3600000
        },
        "foreground": {
          "$ref": "#/$defs/Budget"
        },
        "deep": {
          "$ref": "#/$defs/Budget"
        },
        "background": {
          "$ref": "#/$defs/Budget"
        }
      },
      "required": [],
      "minProperties": 1
    },
    "AffectState": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "valence": {
          "type": "number",
          "minimum": -1,
          "maximum": 1
        },
        "arousal": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "confidence": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        },
        "half_life_ms": {
          "type": "integer",
          "minimum": 60000,
          "maximum": 86400000
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 16
        }
      },
      "required": [
        "valence",
        "arousal",
        "confidence",
        "updated_at",
        "half_life_ms",
        "evidence_refs"
      ]
    },
    "ParticipationDecision": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "action": {
          "type": "string",
          "enum": [
            "observe",
            "investigate",
            "speak"
          ]
        },
        "reason_codes": {
          "type": "array",
          "items": {
            "type": "string",
            "enum": [
              "direct_address",
              "commitment",
              "topic_interest",
              "cooldown",
              "no_relevance",
              "paused",
              "budget",
              "uncertain",
              "unsafe_source"
            ]
          },
          "minItems": 0,
          "maxItems": 16
        },
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 240
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 16
        }
      },
      "required": [
        "action",
        "reason_codes",
        "summary",
        "evidence_refs"
      ]
    },
    "OutboundMessage": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "segments": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Segment"
          },
          "minItems": 1,
          "maxItems": 32
        }
      },
      "required": [
        "segments"
      ]
    },
    "SpeechRecord": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "intent_id": {
          "$ref": "#/$defs/Id"
        },
        "message_index": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "outcome": {
          "type": "string",
          "enum": [
            "accepted",
            "unknown"
          ]
        },
        "recorded_at": {
          "$ref": "#/$defs/Instant"
        },
        "message": {
          "$ref": "#/$defs/OutboundMessage"
        },
        "content_state": {
          "type": "string",
          "enum": [
            "visible",
            "redacted"
          ]
        }
      },
      "required": [
        "intent_id",
        "message_index",
        "outcome",
        "recorded_at",
        "content_state"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "content_state": {
                "const": "redacted"
              }
            }
          },
          "then": {
            "not": {
              "required": [
                "message"
              ]
            }
          },
          "else": {
            "required": [
              "message"
            ]
          }
        }
      ]
    },
    "SpeechActivity": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "recent": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/SpeechRecord"
          },
          "minItems": 0,
          "maxItems": 16
        },
        "last_accepted_at": {
          "$ref": "#/$defs/Instant"
        },
        "last_unknown_at": {
          "$ref": "#/$defs/Instant"
        },
        "cooldown_until": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "recent"
      ]
    },
    "SceneState": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "scene_kind": {
          "type": "string",
          "enum": [
            "private",
            "group"
          ]
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "epoch": {
          "$ref": "#/$defs/Revision"
        },
        "watermark": {
          "$ref": "#/$defs/Revision"
        },
        "policy": {
          "$ref": "#/$defs/ScenePolicy"
        },
        "affect": {
          "$ref": "#/$defs/AffectState"
        },
        "activity": {
          "$ref": "#/$defs/SpeechActivity"
        },
        "last_decision": {
          "$ref": "#/$defs/ParticipationDecision"
        },
        "queued_jobs": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        }
      },
      "required": [
        "scope",
        "scene_kind",
        "revision",
        "epoch",
        "watermark",
        "policy",
        "affect",
        "activity",
        "queued_jobs"
      ]
    },
    "IdentitySnapshot": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "core_rules": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 4096
          },
          "minItems": 0,
          "maxItems": 32
        },
        "interests": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 4096
          },
          "minItems": 0,
          "maxItems": 16
        },
        "expression_preferences": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 4096
          },
          "minItems": 0,
          "maxItems": 16
        },
        "commitment_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "relationship_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 64
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "revision",
        "core_rules",
        "interests",
        "expression_preferences",
        "commitment_refs",
        "relationship_refs",
        "updated_at"
      ]
    },
    "MemoryCandidate": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "kind": {
          "$ref": "#/$defs/MemoryKind"
        },
        "tier": {
          "$ref": "#/$defs/AttentionTier"
        },
        "claim": {
          "type": "string",
          "minLength": 1,
          "maxLength": 8192
        },
        "attribution": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 16
        },
        "confidence": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "inferred": {
          "type": "boolean"
        },
        "source_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 1,
          "maxItems": 32
        },
        "requested_restriction": {
          "$ref": "#/$defs/Restriction"
        },
        "occurred_at": {
          "$ref": "#/$defs/Instant"
        },
        "observed_at": {
          "$ref": "#/$defs/Instant"
        },
        "valid_from": {
          "$ref": "#/$defs/Instant"
        },
        "valid_to": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "scope",
        "kind",
        "tier",
        "claim",
        "attribution",
        "confidence",
        "inferred",
        "source_refs",
        "requested_restriction",
        "occurred_at",
        "observed_at",
        "valid_from"
      ]
    },
    "MemoryRecord": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "kind": {
          "$ref": "#/$defs/MemoryKind"
        },
        "tier": {
          "$ref": "#/$defs/AttentionTier"
        },
        "claim": {
          "type": "string",
          "minLength": 1,
          "maxLength": 8192
        },
        "attribution": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 16
        },
        "confidence": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "inferred": {
          "type": "boolean"
        },
        "source_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 1,
          "maxItems": 32
        },
        "requested_restriction": {
          "$ref": "#/$defs/Restriction"
        },
        "occurred_at": {
          "$ref": "#/$defs/Instant"
        },
        "observed_at": {
          "$ref": "#/$defs/Instant"
        },
        "valid_from": {
          "$ref": "#/$defs/Instant"
        },
        "valid_to": {
          "$ref": "#/$defs/Instant"
        },
        "memory_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "status": {
          "type": "string",
          "enum": [
            "candidate",
            "supported",
            "disputed",
            "superseded",
            "expired"
          ],
          "x-cpp-type": "MemoryStatus"
        },
        "restriction": {
          "$ref": "#/$defs/Restriction"
        },
        "root_source_ids": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 1024,
          "uniqueItems": true
        },
        "revision_at": {
          "$ref": "#/$defs/Instant"
        },
        "supersedes": {
          "$ref": "#/$defs/Id"
        },
        "deleted_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "scope",
        "kind",
        "tier",
        "claim",
        "attribution",
        "confidence",
        "inferred",
        "source_refs",
        "requested_restriction",
        "occurred_at",
        "observed_at",
        "valid_from",
        "memory_id",
        "revision",
        "status",
        "restriction",
        "root_source_ids",
        "revision_at"
      ]
    },
    "MemoryTombstone": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "memory_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "status": {
          "const": "deleted",
          "type": "string"
        },
        "deleted_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "memory_id",
        "revision",
        "scope",
        "status",
        "deleted_at"
      ]
    },
    "MemoryView": {
      "oneOf": [
        {
          "$ref": "#/$defs/MemoryRecord"
        },
        {
          "$ref": "#/$defs/MemoryTombstone"
        }
      ]
    },
    "MemoryQuery": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 4096
        },
        "use": {
          "$ref": "#/$defs/MemoryUse"
        },
        "limit": {
          "type": "integer",
          "minimum": 1,
          "maximum": 32
        },
        "echo_depth": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "echo_items": {
          "type": "integer",
          "minimum": 0,
          "maximum": 16
        },
        "at": {
          "$ref": "#/$defs/Instant"
        },
        "embedding_namespace": {
          "type": "string",
          "minLength": 1,
          "maxLength": 128
        }
      },
      "required": [
        "scope",
        "text",
        "use",
        "limit",
        "echo_depth",
        "echo_items"
      ]
    },
    "EvidenceItem": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "memory": {
          "$ref": "#/$defs/MemoryRecord"
        },
        "excerpt": {
          "type": "string",
          "minLength": 0,
          "maxLength": 2048
        },
        "score": {
          "type": "number"
        },
        "root_source_ids": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 1024,
          "uniqueItems": true
        },
        "association": {
          "type": "string",
          "enum": [
            "direct",
            "evidence_backed",
            "hypothesis"
          ]
        }
      },
      "required": [
        "memory",
        "excerpt",
        "score",
        "root_source_ids",
        "association"
      ]
    },
    "EvidenceBundle": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "items": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceItem"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "degraded": {
          "type": "array",
          "items": {
            "type": "string",
            "enum": [
              "vector_unavailable",
              "embedding_unavailable",
              "rerank_unavailable",
              "recent_only"
            ]
          },
          "minItems": 0,
          "maxItems": 4,
          "uniqueItems": true
        },
        "checked_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "items",
        "degraded",
        "checked_at"
      ]
    },
    "CuriosityGap": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "question": {
          "type": "string",
          "minLength": 1,
          "maxLength": 1024
        },
        "permitted_observation": {
          "type": "string",
          "enum": [
            "evidence_search",
            "evidence_inspect"
          ]
        },
        "stop_condition": {
          "type": "string",
          "enum": [
            "answered",
            "contradicted",
            "observations_exhausted"
          ]
        },
        "max_observations": {
          "type": "integer",
          "minimum": 1,
          "maximum": 4
        }
      },
      "required": [
        "question",
        "permitted_observation",
        "stop_condition",
        "max_observations"
      ]
    },
    "ArtifactKey": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "artifact_id": {
          "$ref": "#/$defs/Id"
        },
        "artifact_kind": {
          "type": "string",
          "enum": [
            "retrieval_policy",
            "scoped_preference",
            "procedure",
            "scheduling"
          ]
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        }
      },
      "required": [
        "artifact_id",
        "artifact_kind"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "enum": [
                  "scoped_preference",
                  "procedure"
                ]
              }
            }
          },
          "then": {
            "required": [
              "scope"
            ]
          }
        }
      ]
    },
    "ArtifactRef": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "key": {
          "$ref": "#/$defs/ArtifactKey"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "key",
        "revision"
      ]
    },
    "JobSpec": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "kind": {
          "type": "string",
          "enum": [
            "foreground",
            "deep",
            "recall",
            "research",
            "consolidate",
            "curiosity",
            "critique",
            "evaluate"
          ]
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "scene_epoch": {
          "$ref": "#/$defs/Revision"
        },
        "identity_revision": {
          "$ref": "#/$defs/Revision"
        },
        "policy_revision": {
          "$ref": "#/$defs/Revision"
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        },
        "question": {
          "type": "string",
          "minLength": 0,
          "maxLength": 4096
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "artifact_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ArtifactRef"
          },
          "minItems": 0,
          "maxItems": 16
        },
        "parent_id": {
          "$ref": "#/$defs/Id"
        },
        "curiosity_gap": {
          "$ref": "#/$defs/CuriosityGap"
        }
      },
      "required": [
        "kind",
        "scope",
        "scene_epoch",
        "identity_revision",
        "policy_revision",
        "budget",
        "deadline_at",
        "question",
        "evidence_refs",
        "artifact_refs"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "kind": {
                "const": "curiosity"
              }
            }
          },
          "then": {
            "required": [
              "curiosity_gap"
            ]
          },
          "else": {
            "not": {
              "required": [
                "curiosity_gap"
              ]
            }
          }
        }
      ]
    },
    "Job": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "job_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "spec": {
          "$ref": "#/$defs/JobSpec"
        },
        "state": {
          "type": "string",
          "enum": [
            "queued",
            "running",
            "completed",
            "cancelled",
            "superseded",
            "expired",
            "failed"
          ]
        },
        "cancellation_requested": {
          "type": "boolean"
        },
        "created_at": {
          "$ref": "#/$defs/Instant"
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        },
        "result_summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1024
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "job_id",
        "revision",
        "spec",
        "state",
        "cancellation_requested",
        "created_at",
        "updated_at"
      ]
    },
    "ReplyDraft": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "draft_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "scene_epoch": {
          "$ref": "#/$defs/Revision"
        },
        "observed_watermark": {
          "$ref": "#/$defs/Revision"
        },
        "identity_revision": {
          "$ref": "#/$defs/Revision"
        },
        "policy_revision": {
          "$ref": "#/$defs/Revision"
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "messages": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/OutboundMessage"
          },
          "minItems": 1,
          "maxItems": 3
        },
        "expires_at": {
          "$ref": "#/$defs/Instant"
        },
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 240
        },
        "reply_to": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "draft_id",
        "revision",
        "scope",
        "scene_epoch",
        "observed_watermark",
        "identity_revision",
        "policy_revision",
        "evidence_refs",
        "messages",
        "expires_at",
        "summary"
      ]
    },
    "MessageReceipt": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "message_index": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "attempt_id": {
          "$ref": "#/$defs/Id"
        },
        "state": {
          "type": "string",
          "enum": [
            "pending",
            "sending",
            "accepted",
            "rejected",
            "unknown",
            "cancelled"
          ]
        },
        "at": {
          "$ref": "#/$defs/Instant"
        },
        "transport_message_id": {
          "$ref": "#/$defs/Id"
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "message_index",
        "attempt_id",
        "state",
        "at"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "state": {
                "const": "accepted"
              }
            }
          },
          "then": {
            "required": [
              "transport_message_id"
            ]
          }
        }
      ]
    },
    "DeliveryIntent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "intent_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "draft": {
          "$ref": "#/$defs/ReplyDraft"
        },
        "state": {
          "type": "string",
          "enum": [
            "admitted",
            "sending",
            "delivered",
            "partial",
            "failed",
            "unknown",
            "cancelled"
          ]
        },
        "message_receipts": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MessageReceipt"
          },
          "minItems": 1,
          "maxItems": 3
        },
        "created_at": {
          "$ref": "#/$defs/Instant"
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "intent_id",
        "revision",
        "draft",
        "state",
        "message_receipts",
        "created_at",
        "updated_at"
      ]
    },
    "RetrievalPolicy": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "lexical_weight": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "vector_weight": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        },
        "rrf_k": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1000
        },
        "echo_depth": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "echo_items": {
          "type": "integer",
          "minimum": 0,
          "maximum": 16
        }
      },
      "required": [
        "lexical_weight",
        "vector_weight",
        "rrf_k",
        "echo_depth",
        "echo_items"
      ],
      "anyOf": [
        {
          "properties": {
            "lexical_weight": {
              "exclusiveMinimum": 0
            }
          }
        },
        {
          "properties": {
            "vector_weight": {
              "exclusiveMinimum": 0
            }
          }
        }
      ]
    },
    "ScopedPreference": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "preference": {
          "type": "string",
          "minLength": 1,
          "maxLength": 1024
        },
        "valid_to": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "scope",
        "preference"
      ]
    },
    "Procedure": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "trigger": {
          "type": "string",
          "minLength": 1,
          "maxLength": 512
        },
        "steps": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 1,
            "maxLength": 1024
          },
          "minItems": 1,
          "maxItems": 8
        },
        "contraindications": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 1024
          },
          "minItems": 0,
          "maxItems": 8
        }
      },
      "required": [
        "scope",
        "trigger",
        "steps",
        "contraindications"
      ]
    },
    "Scheduling": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "background_delay_ms": {
          "type": "integer",
          "minimum": 1000,
          "maximum": 3600000
        },
        "curiosity_budget": {
          "$ref": "#/$defs/Budget"
        },
        "critique_enabled": {
          "type": "boolean"
        }
      },
      "required": [
        "background_delay_ms",
        "curiosity_budget",
        "critique_enabled"
      ]
    },
    "ActiveArtifact": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "key": {
          "$ref": "#/$defs/ArtifactKey"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "payload": {
          "oneOf": [
            {
              "$ref": "#/$defs/RetrievalPolicy"
            },
            {
              "$ref": "#/$defs/ScopedPreference"
            },
            {
              "$ref": "#/$defs/Procedure"
            },
            {
              "$ref": "#/$defs/Scheduling"
            }
          ],
          "x-cpp-type": "Json"
        },
        "candidate_id": {
          "$ref": "#/$defs/Id"
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "key",
        "revision",
        "payload",
        "updated_at"
      ]
    },
    "ModelCapabilities": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "provider_id": {
          "$ref": "#/$defs/Id"
        },
        "model_id": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "model_revision": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "streaming": {
          "type": "boolean"
        },
        "tools": {
          "type": "boolean"
        },
        "json_schema": {
          "type": "boolean"
        },
        "remote_cancel": {
          "type": "boolean"
        },
        "max_input_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "max_output_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        }
      },
      "required": [
        "provider_id",
        "model_id",
        "model_revision",
        "streaming",
        "tools",
        "json_schema",
        "remote_cancel",
        "max_input_tokens",
        "max_output_tokens"
      ]
    },
    "Usage": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "model_calls": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "tool_attempts": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "input_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "output_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "wall_ms": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        }
      },
      "required": [
        "model_calls",
        "tool_attempts",
        "input_tokens",
        "output_tokens",
        "wall_ms"
      ]
    },
    "MetricRule": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "name": {
          "type": "string",
          "minLength": 1,
          "maxLength": 128
        },
        "direction": {
          "type": "string",
          "enum": [
            "higher",
            "lower"
          ]
        },
        "min_cases": {
          "type": "integer",
          "minimum": 1,
          "maximum": 4294967295
        },
        "min_improvement": {
          "type": "number",
          "minimum": 0
        },
        "max_regression": {
          "type": "number",
          "minimum": 0
        }
      },
      "required": [
        "name",
        "direction",
        "min_cases",
        "min_improvement",
        "max_regression"
      ]
    },
    "EvaluationManifest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "manifest_id": {
          "$ref": "#/$defs/Id"
        },
        "fixture_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "split_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "model": {
          "$ref": "#/$defs/ModelCapabilities"
        },
        "seed": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        },
        "baseline": {
          "$ref": "#/$defs/ArtifactRef"
        },
        "candidate": {
          "$ref": "#/$defs/ArtifactRef"
        },
        "evaluator_version": {
          "type": "string",
          "minLength": 1,
          "maxLength": 128
        },
        "rules": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MetricRule"
          },
          "minItems": 1,
          "maxItems": 128
        }
      },
      "required": [
        "manifest_id",
        "fixture_sha256",
        "split_sha256",
        "model",
        "seed",
        "budget",
        "baseline",
        "candidate",
        "evaluator_version",
        "rules"
      ]
    },
    "MetricValue": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "name": {
          "type": "string",
          "minLength": 1,
          "maxLength": 128
        },
        "baseline": {
          "type": "number"
        },
        "candidate": {
          "type": "number"
        }
      },
      "required": [
        "name",
        "baseline",
        "candidate"
      ]
    },
    "EvaluationResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "experiment_id": {
          "$ref": "#/$defs/Id"
        },
        "manifest_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "usage": {
          "$ref": "#/$defs/Usage"
        },
        "fixture_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "baseline_revision": {
          "$ref": "#/$defs/Revision"
        },
        "candidate_revision": {
          "$ref": "#/$defs/Revision"
        },
        "sample_count": {
          "type": "integer",
          "minimum": 1,
          "maximum": 4294967295
        },
        "metrics": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MetricValue"
          },
          "minItems": 1,
          "maxItems": 128
        },
        "safety_failures": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        },
        "eligible": {
          "type": "boolean"
        }
      },
      "required": [
        "experiment_id",
        "manifest_sha256",
        "usage",
        "fixture_sha256",
        "baseline_revision",
        "candidate_revision",
        "sample_count",
        "metrics",
        "safety_failures",
        "budget",
        "eligible"
      ]
    },
    "ActivationRecord": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "previous_artifact_revision": {
          "$ref": "#/$defs/Revision"
        },
        "limited_artifact_revision": {
          "$ref": "#/$defs/Revision"
        },
        "activated_at": {
          "$ref": "#/$defs/Instant"
        },
        "expires_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "previous_artifact_revision",
        "limited_artifact_revision",
        "activated_at",
        "expires_at"
      ]
    },
    "EvolutionProposal": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "target": {
          "$ref": "#/$defs/ArtifactKey"
        },
        "artifact_kind": {
          "type": "string",
          "enum": [
            "retrieval_policy",
            "scoped_preference",
            "procedure",
            "scheduling"
          ]
        },
        "base_revision": {
          "$ref": "#/$defs/Revision"
        },
        "payload": {
          "oneOf": [
            {
              "$ref": "#/$defs/RetrievalPolicy"
            },
            {
              "$ref": "#/$defs/ScopedPreference"
            },
            {
              "$ref": "#/$defs/Procedure"
            },
            {
              "$ref": "#/$defs/Scheduling"
            }
          ],
          "x-cpp-type": "Json"
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 1,
          "maxItems": 32
        },
        "holdout_id": {
          "$ref": "#/$defs/Id"
        },
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1024
        }
      },
      "required": [
        "target",
        "artifact_kind",
        "base_revision",
        "payload",
        "evidence_refs",
        "holdout_id",
        "summary"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "retrieval_policy"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/RetrievalPolicy"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "retrieval_policy"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "scoped_preference"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/ScopedPreference"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "scoped_preference"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "procedure"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/Procedure"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "procedure"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "scheduling"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/Scheduling"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "scheduling"
                  }
                }
              }
            }
          }
        }
      ]
    },
    "EvolutionCandidate": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "candidate_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "target": {
          "$ref": "#/$defs/ArtifactKey"
        },
        "artifact_kind": {
          "type": "string",
          "enum": [
            "retrieval_policy",
            "scoped_preference",
            "procedure",
            "scheduling"
          ]
        },
        "base_revision": {
          "$ref": "#/$defs/Revision"
        },
        "payload": {
          "oneOf": [
            {
              "$ref": "#/$defs/RetrievalPolicy"
            },
            {
              "$ref": "#/$defs/ScopedPreference"
            },
            {
              "$ref": "#/$defs/Procedure"
            },
            {
              "$ref": "#/$defs/Scheduling"
            }
          ],
          "x-cpp-type": "Json"
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 1,
          "maxItems": 32
        },
        "holdout_id": {
          "$ref": "#/$defs/Id"
        },
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1024
        },
        "state": {
          "type": "string",
          "enum": [
            "proposed",
            "evaluating",
            "eligible",
            "limited",
            "promoted",
            "rejected",
            "rolled_back"
          ]
        },
        "evaluation": {
          "$ref": "#/$defs/EvaluationResult"
        },
        "activation": {
          "$ref": "#/$defs/ActivationRecord"
        }
      },
      "required": [
        "candidate_id",
        "revision",
        "target",
        "artifact_kind",
        "base_revision",
        "payload",
        "evidence_refs",
        "holdout_id",
        "summary",
        "state"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "retrieval_policy"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/RetrievalPolicy"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "retrieval_policy"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "scoped_preference"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/ScopedPreference"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "scoped_preference"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "procedure"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/Procedure"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "procedure"
                  }
                }
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "artifact_kind": {
                "const": "scheduling"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/Scheduling"
              },
              "target": {
                "properties": {
                  "artifact_kind": {
                    "const": "scheduling"
                  }
                }
              }
            }
          }
        }
      ]
    },
    "EvolutionTransition": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "candidate_id": {
          "$ref": "#/$defs/Id"
        },
        "expected_candidate_revision": {
          "$ref": "#/$defs/Revision"
        },
        "target": {
          "$ref": "#/$defs/ArtifactKey"
        },
        "expected_active_revision": {
          "$ref": "#/$defs/Revision"
        },
        "action": {
          "type": "string",
          "enum": [
            "evaluate",
            "record_evaluation",
            "activate",
            "promote",
            "rollback",
            "expire",
            "reject"
          ]
        },
        "evaluation": {
          "$ref": "#/$defs/EvaluationResult"
        },
        "holdout_id": {
          "$ref": "#/$defs/Id"
        },
        "reason": {
          "type": "string",
          "minLength": 0,
          "maxLength": 512
        }
      },
      "required": [
        "candidate_id",
        "expected_candidate_revision",
        "target",
        "expected_active_revision",
        "action"
      ]
    },
    "EvolutionTransitionResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "candidate": {
          "$ref": "#/$defs/EvolutionCandidate"
        },
        "active_artifact": {
          "$ref": "#/$defs/ActiveArtifact"
        },
        "invalidated_jobs": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        }
      },
      "required": [
        "candidate",
        "invalidated_jobs"
      ]
    },
    "StateKey": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "kind": {
          "type": "string",
          "enum": [
            "identity",
            "evolution",
            "active_artifact",
            "budgets",
            "experiment"
          ]
        },
        "id": {
          "$ref": "#/$defs/Id"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        }
      },
      "required": [
        "kind",
        "id"
      ]
    },
    "StateRecord": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "kind": {
          "type": "string",
          "enum": [
            "identity",
            "evolution",
            "active_artifact",
            "budgets",
            "experiment"
          ]
        },
        "id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "payload": {
          "x-cpp-type": "Json"
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        }
      },
      "required": [
        "kind",
        "id",
        "revision",
        "payload",
        "evidence_refs",
        "updated_at"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "kind": {
                "const": "identity"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/IdentitySnapshot"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "kind": {
                "const": "evolution"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/EvolutionCandidate"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "kind": {
                "const": "active_artifact"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/ActiveArtifact"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "kind": {
                "const": "budgets"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/BudgetConfiguration"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "kind": {
                "const": "experiment"
              }
            }
          },
          "then": {
            "properties": {
              "payload": {
                "$ref": "#/$defs/ExperimentRecord"
              }
            }
          }
        }
      ]
    },
    "AppendEventResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "disposition": {
          "type": "string",
          "enum": [
            "inserted",
            "duplicate",
            "conflict"
          ]
        },
        "event": {
          "$ref": "#/$defs/NormalizedEvent"
        },
        "scene": {
          "$ref": "#/$defs/SceneState"
        }
      },
      "required": [
        "disposition",
        "event",
        "scene"
      ]
    },
    "LineageEdge": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "from": {
          "$ref": "#/$defs/Id"
        },
        "to": {
          "$ref": "#/$defs/Id"
        },
        "relation": {
          "type": "string",
          "enum": [
            "source",
            "supersedes",
            "supports",
            "contradicts",
            "hypothesis"
          ]
        }
      },
      "required": [
        "from",
        "to",
        "relation"
      ]
    },
    "LineageView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "root": {
          "$ref": "#/$defs/MemoryView"
        },
        "nodes": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MemoryView"
          },
          "minItems": 0,
          "maxItems": 128
        },
        "edges": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/LineageEdge"
          },
          "minItems": 0,
          "maxItems": 256
        },
        "truncated": {
          "type": "boolean"
        }
      },
      "required": [
        "root",
        "nodes",
        "edges",
        "truncated"
      ]
    },
    "CorrectionResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "previous": {
          "$ref": "#/$defs/MemoryRecord"
        },
        "replacement": {
          "$ref": "#/$defs/MemoryRecord"
        }
      },
      "required": [
        "previous",
        "replacement"
      ]
    },
    "DeletionResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "memory_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "descendants_tombstoned": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "purge_state": {
          "type": "string",
          "enum": [
            "pending",
            "complete"
          ]
        },
        "backup_policy": {
          "type": "string",
          "enum": [
            "pending"
          ]
        }
      },
      "required": [
        "memory_id",
        "revision",
        "descendants_tombstoned",
        "purge_state",
        "backup_policy"
      ]
    },
    "DecisionContext": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "job": {
          "$ref": "#/$defs/Job"
        },
        "scene": {
          "$ref": "#/$defs/SceneState"
        },
        "events": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/NormalizedEvent"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "identity": {
          "$ref": "#/$defs/IdentitySnapshot"
        },
        "evidence": {
          "$ref": "#/$defs/EvidenceBundle"
        },
        "active_artifacts": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ActiveArtifact"
          },
          "minItems": 0,
          "maxItems": 16
        }
      },
      "required": [
        "job",
        "scene",
        "events",
        "identity",
        "evidence",
        "active_artifacts"
      ]
    },
    "CognitionResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "decision": {
          "$ref": "#/$defs/ParticipationDecision"
        },
        "draft": {
          "$ref": "#/$defs/ReplyDraft"
        },
        "memory_proposals": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MemoryCandidate"
          },
          "minItems": 0,
          "maxItems": 8
        },
        "followups": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/JobSpec"
          },
          "minItems": 0,
          "maxItems": 4
        },
        "affect": {
          "$ref": "#/$defs/AffectState"
        }
      },
      "required": [
        "decision",
        "memory_proposals",
        "followups",
        "affect"
      ]
    },
    "JobResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1024
        },
        "evidence_refs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvidenceRef"
          },
          "minItems": 0,
          "maxItems": 32
        },
        "memory_proposals": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/MemoryCandidate"
          },
          "minItems": 0,
          "maxItems": 8
        },
        "followups": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/JobSpec"
          },
          "minItems": 0,
          "maxItems": 4
        },
        "evolution_candidate": {
          "$ref": "#/$defs/EvolutionCandidate"
        }
      },
      "required": [
        "summary",
        "evidence_refs",
        "memory_proposals",
        "followups"
      ]
    },
    "SendRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "intent_id": {
          "$ref": "#/$defs/Id"
        },
        "attempt_id": {
          "$ref": "#/$defs/Id"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "message_index": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "message": {
          "$ref": "#/$defs/OutboundMessage"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        },
        "reply_to": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "intent_id",
        "attempt_id",
        "scope",
        "message_index",
        "message",
        "deadline_at"
      ]
    },
    "SendOutcome": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "state": {
          "type": "string",
          "enum": [
            "accepted",
            "rejected",
            "unknown"
          ]
        },
        "transport_message_id": {
          "$ref": "#/$defs/Id"
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "state"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "state": {
                "const": "accepted"
              }
            }
          },
          "then": {
            "required": [
              "transport_message_id"
            ]
          }
        }
      ]
    },
    "OperatorEvent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "event_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "actor_id": {
          "$ref": "#/$defs/Id"
        },
        "recorded_at": {
          "$ref": "#/$defs/Instant"
        },
        "action": {
          "type": "string",
          "minLength": 0,
          "maxLength": 128
        },
        "summary": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1024
        },
        "restriction": {
          "$ref": "#/$defs/Restriction"
        }
      },
      "required": [
        "event_id",
        "revision",
        "scope",
        "actor_id",
        "recorded_at",
        "action",
        "summary",
        "restriction"
      ]
    },
    "EvidenceView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "ref": {
          "$ref": "#/$defs/EvidenceRef"
        },
        "state": {
          "type": "string",
          "enum": [
            "current",
            "superseded",
            "deleted"
          ]
        },
        "event": {
          "$ref": "#/$defs/NormalizedEvent"
        },
        "memory": {
          "$ref": "#/$defs/MemoryView"
        },
        "operator_event": {
          "$ref": "#/$defs/OperatorEvent"
        }
      },
      "required": [
        "ref",
        "state"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "ref": {
                "properties": {
                  "kind": {
                    "const": "event"
                  }
                }
              }
            }
          },
          "then": {
            "anyOf": [
              {
                "required": [
                  "event"
                ],
                "not": {
                  "anyOf": [
                    {
                      "required": [
                        "memory"
                      ]
                    },
                    {
                      "required": [
                        "operator_event"
                      ]
                    }
                  ]
                }
              },
              {
                "properties": {
                  "state": {
                    "const": "deleted"
                  }
                },
                "not": {
                  "anyOf": [
                    {
                      "required": [
                        "event"
                      ]
                    },
                    {
                      "required": [
                        "memory"
                      ]
                    },
                    {
                      "required": [
                        "operator_event"
                      ]
                    }
                  ]
                }
              }
            ]
          }
        },
        {
          "if": {
            "properties": {
              "ref": {
                "properties": {
                  "kind": {
                    "const": "memory"
                  }
                }
              }
            }
          },
          "then": {
            "anyOf": [
              {
                "required": [
                  "memory"
                ],
                "not": {
                  "anyOf": [
                    {
                      "required": [
                        "event"
                      ]
                    },
                    {
                      "required": [
                        "operator_event"
                      ]
                    }
                  ]
                }
              }
            ]
          }
        },
        {
          "if": {
            "properties": {
              "ref": {
                "properties": {
                  "kind": {
                    "const": "operator_event"
                  }
                }
              }
            }
          },
          "then": {
            "anyOf": [
              {
                "required": [
                  "operator_event"
                ],
                "not": {
                  "anyOf": [
                    {
                      "required": [
                        "event"
                      ]
                    },
                    {
                      "required": [
                        "memory"
                      ]
                    }
                  ]
                }
              },
              {
                "properties": {
                  "state": {
                    "const": "deleted"
                  }
                },
                "not": {
                  "anyOf": [
                    {
                      "required": [
                        "event"
                      ]
                    },
                    {
                      "required": [
                        "memory"
                      ]
                    },
                    {
                      "required": [
                        "operator_event"
                      ]
                    }
                  ]
                }
              }
            ]
          }
        }
      ]
    },
    "EvidenceSearchArgs": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 4096
        },
        "limit": {
          "type": "integer",
          "minimum": 1,
          "maximum": 32
        },
        "echo_depth": {
          "type": "integer",
          "minimum": 0,
          "maximum": 2
        },
        "echo_items": {
          "type": "integer",
          "minimum": 0,
          "maximum": 16
        }
      },
      "required": [
        "text",
        "limit",
        "echo_depth",
        "echo_items"
      ]
    },
    "EvidenceInspectArgs": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "memory_id": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "memory_id"
      ]
    },
    "ToolCall": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "id": {
          "$ref": "#/$defs/Id"
        },
        "name": {
          "type": "string",
          "minLength": 1,
          "maxLength": 64,
          "pattern": "^[A-Za-z0-9_-]{1,64}$"
        },
        "arguments": {
          "x-cpp-type": "Json"
        }
      },
      "required": [
        "id",
        "name",
        "arguments"
      ]
    },
    "ModelMessage": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "role": {
          "type": "string",
          "enum": [
            "system",
            "user",
            "assistant",
            "tool"
          ]
        },
        "content": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1048576
        },
        "tool_call_id": {
          "$ref": "#/$defs/Id"
        },
        "tool_calls": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ToolCall"
          },
          "minItems": 1,
          "maxItems": 2
        }
      },
      "required": [
        "role"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "role": {
                "const": "assistant"
              }
            }
          },
          "then": {
            "anyOf": [
              {
                "required": [
                  "content"
                ]
              },
              {
                "required": [
                  "tool_calls"
                ]
              }
            ]
          },
          "else": {
            "required": [
              "content"
            ]
          }
        },
        {
          "if": {
            "properties": {
              "role": {
                "const": "tool"
              }
            }
          },
          "then": {
            "required": [
              "tool_call_id"
            ]
          },
          "else": {
            "not": {
              "required": [
                "tool_call_id"
              ]
            }
          }
        }
      ]
    },
    "ToolDefinition": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "name": {
          "type": "string",
          "minLength": 1,
          "maxLength": 64,
          "pattern": "^[A-Za-z0-9_-]{1,64}$"
        },
        "description": {
          "type": "string",
          "minLength": 0,
          "maxLength": 4096
        },
        "input_schema": {
          "x-cpp-type": "Json"
        }
      },
      "required": [
        "name",
        "description",
        "input_schema"
      ]
    },
    "ModelRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "job_id": {
          "$ref": "#/$defs/Id"
        },
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "messages": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ModelMessage"
          },
          "minItems": 1,
          "maxItems": 128
        },
        "tools": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ToolDefinition"
          },
          "minItems": 0,
          "maxItems": 2
        },
        "response_schema": {
          "x-cpp-type": "Json"
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "request_id",
        "job_id",
        "scope",
        "messages",
        "tools",
        "response_schema",
        "budget",
        "deadline_at"
      ]
    },
    "ModelResponse": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1048576
        },
        "structured": {
          "x-cpp-type": "Json",
          "not": {
            "type": "null"
          }
        },
        "tool_calls": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ToolCall"
          },
          "minItems": 0,
          "maxItems": 2
        },
        "input_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "output_tokens": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "finish_reason": {
          "type": "string",
          "minLength": 0,
          "maxLength": 128
        }
      },
      "required": [
        "text",
        "tool_calls",
        "input_tokens",
        "output_tokens",
        "finish_reason"
      ]
    },
    "ModelDelta": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 1048576
        },
        "done": {
          "type": "boolean"
        }
      },
      "required": [
        "request_id",
        "text",
        "done"
      ]
    },
    "WorkerCapability": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "operation": {
          "type": "string",
          "enum": [
            "embed",
            "rerank",
            "classify"
          ]
        },
        "model_id": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "model_revision": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "dimensions": {
          "type": "integer",
          "minimum": 0,
          "maximum": 65536
        },
        "max_input_bytes": {
          "type": "integer",
          "minimum": 1,
          "maximum": 65536
        },
        "max_concurrency": {
          "type": "integer",
          "minimum": 1,
          "maximum": 4
        },
        "ready": {
          "type": "boolean"
        }
      },
      "required": [
        "operation",
        "model_id",
        "model_revision",
        "dimensions",
        "max_input_bytes",
        "max_concurrency",
        "ready"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "operation": {
                "const": "embed"
              }
            }
          },
          "then": {
            "properties": {
              "dimensions": {
                "minimum": 1
              }
            }
          },
          "else": {
            "properties": {
              "dimensions": {
                "const": 0
              }
            }
          }
        }
      ]
    },
    "WorkerHello": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "hello"
          ]
        },
        "protocol": {
          "type": "integer",
          "const": 1
        },
        "worker_id": {
          "$ref": "#/$defs/Id"
        },
        "session_id": {
          "$ref": "#/$defs/Id"
        },
        "capabilities": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/WorkerCapability"
          },
          "minItems": 0,
          "maxItems": 16
        }
      },
      "required": [
        "type",
        "protocol",
        "worker_id",
        "session_id",
        "capabilities"
      ]
    },
    "WorkerWelcome": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "welcome"
          ]
        },
        "generation": {
          "$ref": "#/$defs/Revision"
        },
        "heartbeat_interval_ms": {
          "type": "integer",
          "minimum": 15000,
          "maximum": 15000
        }
      },
      "required": [
        "type",
        "generation",
        "heartbeat_interval_ms"
      ]
    },
    "EmbedInput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "texts": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 65536
          },
          "minItems": 1,
          "maxItems": 16
        }
      },
      "required": [
        "texts"
      ]
    },
    "RerankInput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "query": {
          "type": "string",
          "minLength": 0,
          "maxLength": 65536
        },
        "documents": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 0,
            "maxLength": 65536
          },
          "minItems": 1,
          "maxItems": 32
        }
      },
      "required": [
        "query",
        "documents"
      ]
    },
    "ClassifyInput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "text": {
          "type": "string",
          "minLength": 0,
          "maxLength": 65536
        },
        "labels": {
          "type": "array",
          "items": {
            "type": "string",
            "minLength": 1,
            "maxLength": 256
          },
          "minItems": 1,
          "maxItems": 16,
          "uniqueItems": true
        }
      },
      "required": [
        "text",
        "labels"
      ]
    },
    "EmbedOutput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "vectors": {
          "type": "array",
          "items": {
            "type": "array",
            "items": {
              "type": "number"
            },
            "minItems": 1,
            "maxItems": 65536
          },
          "minItems": 1,
          "maxItems": 16
        }
      },
      "required": [
        "vectors"
      ]
    },
    "RerankOutput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scores": {
          "type": "array",
          "items": {
            "type": "number"
          },
          "minItems": 1,
          "maxItems": 32
        }
      },
      "required": [
        "scores"
      ]
    },
    "LabelScore": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "label": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "score": {
          "type": "number",
          "minimum": 0,
          "maximum": 1
        }
      },
      "required": [
        "label",
        "score"
      ]
    },
    "ClassifyOutput": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "label": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "scores": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/LabelScore"
          },
          "minItems": 1,
          "maxItems": 16
        }
      },
      "required": [
        "label",
        "scores"
      ]
    },
    "WorkerRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "infer"
          ]
        },
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "generation": {
          "$ref": "#/$defs/Revision"
        },
        "operation": {
          "type": "string",
          "enum": [
            "embed",
            "rerank",
            "classify"
          ]
        },
        "model_id": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "model_revision": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "dimensions": {
          "type": "integer",
          "minimum": 0,
          "maximum": 65536
        },
        "embedding_namespace": {
          "type": "string",
          "minLength": 68,
          "maxLength": 68,
          "pattern": "^emb_[0-9a-f]{64}$"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        },
        "input": {
          "oneOf": [
            {
              "$ref": "#/$defs/EmbedInput"
            },
            {
              "$ref": "#/$defs/RerankInput"
            },
            {
              "$ref": "#/$defs/ClassifyInput"
            }
          ],
          "x-cpp-type": "Json"
        }
      },
      "required": [
        "type",
        "request_id",
        "generation",
        "operation",
        "model_id",
        "model_revision",
        "dimensions",
        "embedding_namespace",
        "deadline_at",
        "input"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "operation": {
                "const": "embed"
              }
            }
          },
          "then": {
            "properties": {
              "input": {
                "$ref": "#/$defs/EmbedInput"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "operation": {
                "const": "rerank"
              }
            }
          },
          "then": {
            "properties": {
              "input": {
                "$ref": "#/$defs/RerankInput"
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "operation": {
                "const": "classify"
              }
            }
          },
          "then": {
            "properties": {
              "input": {
                "$ref": "#/$defs/ClassifyInput"
              }
            }
          }
        }
      ]
    },
    "WorkerResult": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "result"
          ]
        },
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "generation": {
          "$ref": "#/$defs/Revision"
        },
        "embedding_namespace": {
          "type": "string",
          "minLength": 68,
          "maxLength": 68,
          "pattern": "^emb_[0-9a-f]{64}$"
        },
        "output": {
          "oneOf": [
            {
              "$ref": "#/$defs/EmbedOutput"
            },
            {
              "$ref": "#/$defs/RerankOutput"
            },
            {
              "$ref": "#/$defs/ClassifyOutput"
            }
          ],
          "x-cpp-type": "Json"
        }
      },
      "required": [
        "type",
        "request_id",
        "generation",
        "embedding_namespace",
        "output"
      ]
    },
    "WorkerError": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "error"
          ]
        },
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "generation": {
          "$ref": "#/$defs/Revision"
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "type",
        "request_id",
        "generation",
        "error"
      ]
    },
    "WorkerCancel": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "cancel"
          ]
        },
        "request_id": {
          "$ref": "#/$defs/Id"
        },
        "generation": {
          "$ref": "#/$defs/Revision"
        }
      },
      "required": [
        "type",
        "request_id",
        "generation"
      ]
    },
    "WorkerPing": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "type": {
          "type": "string",
          "enum": [
            "ping",
            "pong"
          ]
        },
        "session_id": {
          "$ref": "#/$defs/Id"
        },
        "at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "type",
        "session_id",
        "at"
      ]
    },
    "WorkerView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "worker_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "state": {
          "type": "string",
          "enum": [
            "offline",
            "connecting",
            "ready",
            "degraded"
          ]
        },
        "capabilities": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/WorkerCapability"
          },
          "minItems": 0,
          "maxItems": 16
        },
        "active_jobs": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "last_seen_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "worker_id",
        "revision",
        "state",
        "capabilities",
        "active_jobs",
        "last_seen_at"
      ]
    },
    "SessionView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "principal_id": {
          "$ref": "#/$defs/Id"
        },
        "role": {
          "type": "string",
          "enum": [
            "viewer",
            "operator",
            "admin"
          ]
        },
        "allowed_scenes": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Id"
          },
          "minItems": 0,
          "maxItems": 1024,
          "uniqueItems": true
        },
        "policy_revision": {
          "$ref": "#/$defs/Revision"
        },
        "csrf_token": {
          "type": "string",
          "minLength": 32,
          "maxLength": 256
        },
        "expires_at": {
          "$ref": "#/$defs/Instant"
        }
      },
      "required": [
        "principal_id",
        "role",
        "allowed_scenes",
        "policy_revision",
        "csrf_token",
        "expires_at"
      ]
    },
    "CreateJobRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scene_id": {
          "$ref": "#/$defs/Id"
        },
        "kind": {
          "type": "string",
          "enum": [
            "deep",
            "research",
            "recall",
            "consolidate",
            "curiosity",
            "critique"
          ]
        },
        "question": {
          "type": "string",
          "minLength": 0,
          "maxLength": 4096
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        },
        "deadline_at": {
          "$ref": "#/$defs/Instant"
        },
        "curiosity_gap": {
          "$ref": "#/$defs/CuriosityGap"
        }
      },
      "required": [
        "scene_id",
        "kind",
        "question",
        "budget",
        "deadline_at"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "kind": {
                "const": "curiosity"
              }
            }
          },
          "then": {
            "required": [
              "curiosity_gap"
            ]
          },
          "else": {
            "not": {
              "required": [
                "curiosity_gap"
              ]
            }
          }
        }
      ]
    },
    "BudgetConfiguration": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "model_concurrency": {
          "type": "integer",
          "minimum": 1,
          "maximum": 16
        },
        "foreground_reserve": {
          "type": "integer",
          "minimum": 1,
          "maximum": 16
        },
        "foreground_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "background_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "per_scene_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "foreground": {
          "$ref": "#/$defs/Budget"
        },
        "deep": {
          "$ref": "#/$defs/Budget"
        },
        "background": {
          "$ref": "#/$defs/Budget"
        }
      },
      "required": [
        "revision",
        "model_concurrency",
        "foreground_reserve",
        "foreground_queue",
        "background_queue",
        "per_scene_queue",
        "foreground",
        "deep",
        "background"
      ],
      "format": "qq-budget"
    },
    "BudgetPatch": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "model_concurrency": {
          "type": "integer",
          "minimum": 1,
          "maximum": 16
        },
        "foreground_reserve": {
          "type": "integer",
          "minimum": 1,
          "maximum": 16
        },
        "foreground_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "background_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "per_scene_queue": {
          "type": "integer",
          "minimum": 1,
          "maximum": 1024
        },
        "foreground": {
          "$ref": "#/$defs/Budget"
        },
        "deep": {
          "$ref": "#/$defs/Budget"
        },
        "background": {
          "$ref": "#/$defs/Budget"
        }
      },
      "required": [],
      "minProperties": 1,
      "format": "qq-budget"
    },
    "ExperimentSpec": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "hypothesis": {
          "type": "string",
          "enum": [
            "h1_echo",
            "h2_scenes",
            "h3_curiosity",
            "h4_expression",
            "h5_evolution"
          ]
        },
        "holdout_id": {
          "$ref": "#/$defs/Id"
        },
        "model_id": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "model_revision": {
          "type": "string",
          "minLength": 1,
          "maxLength": 256
        },
        "seed": {
          "type": "integer",
          "minimum": 0,
          "maximum": 4294967295
        },
        "budget": {
          "$ref": "#/$defs/Budget"
        }
      },
      "required": [
        "hypothesis",
        "holdout_id",
        "model_id",
        "model_revision",
        "seed",
        "budget"
      ]
    },
    "ExperimentRecord": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "experiment_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "spec": {
          "$ref": "#/$defs/ExperimentSpec"
        },
        "state": {
          "type": "string",
          "enum": [
            "queued",
            "running",
            "completed",
            "failed",
            "cancelled"
          ]
        },
        "fixture_sha256": {
          "type": "string",
          "minLength": 64,
          "maxLength": 64,
          "pattern": "^[0-9a-f]{64}$"
        },
        "created_at": {
          "$ref": "#/$defs/Instant"
        },
        "updated_at": {
          "$ref": "#/$defs/Instant"
        },
        "result": {
          "$ref": "#/$defs/EvaluationResult"
        },
        "error": {
          "$ref": "#/$defs/Error"
        }
      },
      "required": [
        "experiment_id",
        "revision",
        "spec",
        "state",
        "fixture_sha256",
        "created_at",
        "updated_at"
      ]
    },
    "IdentityView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "scope": {
          "$ref": "#/$defs/Scope"
        },
        "snapshot": {
          "$ref": "#/$defs/IdentitySnapshot"
        }
      },
      "required": [
        "scope",
        "snapshot"
      ]
    },
    "ControlSnapshot": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "schema_version": {
          "type": "string",
          "enum": [
            "1"
          ]
        },
        "generated_at": {
          "$ref": "#/$defs/Instant"
        },
        "cursor": {
          "type": "string",
          "minLength": 1,
          "maxLength": 4096
        },
        "scenes": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/SceneState"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "jobs": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/Job"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "deliveries": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/DeliveryIntent"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "workers": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/WorkerView"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "identity": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/IdentityView"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "evolution": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/EvolutionCandidate"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "experiments": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ExperimentRecord"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "budgets": {
          "$ref": "#/$defs/BudgetConfiguration"
        }
      },
      "required": [
        "schema_version",
        "generated_at",
        "cursor",
        "scenes",
        "jobs",
        "deliveries",
        "workers",
        "identity"
      ]
    },
    "RefreshView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "refresh": {
          "type": "boolean",
          "const": true
        }
      },
      "required": [
        "id",
        "revision",
        "refresh"
      ]
    },
    "ProjectionEvent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "schema_version": {
          "type": "string",
          "enum": [
            "1"
          ]
        },
        "event_id": {
          "$ref": "#/$defs/Id"
        },
        "kind": {
          "type": "string",
          "enum": [
            "scene.updated",
            "job.updated",
            "delivery.updated",
            "memory.updated",
            "memory.deleted",
            "identity.updated",
            "budget.updated",
            "worker.updated",
            "evolution.updated",
            "experiment.updated"
          ]
        },
        "aggregate_kind": {
          "type": "string",
          "enum": [
            "scene",
            "job",
            "delivery",
            "memory",
            "identity",
            "budget",
            "worker",
            "evolution",
            "experiment"
          ]
        },
        "aggregate_id": {
          "$ref": "#/$defs/Id"
        },
        "revision": {
          "$ref": "#/$defs/Revision"
        },
        "recorded_at": {
          "$ref": "#/$defs/Instant"
        },
        "data": {
          "x-cpp-type": "Json"
        }
      },
      "required": [
        "schema_version",
        "event_id",
        "kind",
        "aggregate_kind",
        "aggregate_id",
        "revision",
        "recorded_at",
        "data"
      ],
      "allOf": [
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "scene"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/SceneState"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "scene.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "job"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/Job"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "job.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "delivery"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/DeliveryIntent"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "delivery.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "memory"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/MemoryView"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "memory.updated",
                  "memory.deleted"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "identity"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/IdentityView"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "identity.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "budget"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/BudgetConfiguration"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "budget.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "worker"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/WorkerView"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "worker.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "evolution"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/EvolutionCandidate"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "evolution.updated"
                ]
              }
            }
          }
        },
        {
          "if": {
            "properties": {
              "aggregate_kind": {
                "const": "experiment"
              }
            }
          },
          "then": {
            "properties": {
              "data": {
                "oneOf": [
                  {
                    "$ref": "#/$defs/ExperimentRecord"
                  },
                  {
                    "$ref": "#/$defs/RefreshView"
                  }
                ]
              },
              "kind": {
                "enum": [
                  "experiment.updated"
                ]
              }
            }
          }
        }
      ]
    },
    "ProjectionBatch": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "items": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ProjectionEvent"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "cursor": {
          "type": "string",
          "minLength": 1,
          "maxLength": 4096
        },
        "has_more": {
          "type": "boolean"
        }
      },
      "required": [
        "items",
        "cursor",
        "has_more"
      ]
    },
    "ListQuery": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "collection": {
          "type": "string",
          "enum": [
            "scenes",
            "events",
            "jobs",
            "deliveries",
            "identity_history",
            "workers",
            "evolution",
            "experiments"
          ]
        },
        "limit": {
          "type": "integer",
          "minimum": 1,
          "maximum": 100
        },
        "scene_id": {
          "$ref": "#/$defs/Id"
        },
        "state": {
          "type": "string",
          "minLength": 0,
          "maxLength": 64
        },
        "cursor": {
          "type": "string",
          "minLength": 1,
          "maxLength": 4096
        }
      },
      "required": [
        "collection",
        "limit"
      ]
    },
    "RecordPage": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "items": {
          "type": "array",
          "items": {
            "oneOf": [
              {
                "$ref": "#/$defs/SceneState"
              },
              {
                "$ref": "#/$defs/NormalizedEvent"
              },
              {
                "$ref": "#/$defs/Job"
              },
              {
                "$ref": "#/$defs/DeliveryIntent"
              },
              {
                "$ref": "#/$defs/StateRecord"
              },
              {
                "$ref": "#/$defs/WorkerView"
              },
              {
                "$ref": "#/$defs/EvolutionCandidate"
              },
              {
                "$ref": "#/$defs/ExperimentRecord"
              }
            ],
            "x-cpp-type": "Json"
          },
          "minItems": 0,
          "maxItems": 100
        },
        "next_cursor": {
          "type": "string",
          "minLength": 1,
          "maxLength": 4096
        }
      },
      "required": [
        "items"
      ]
    },
    "HealthView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "status": {
          "type": "string",
          "enum": [
            "ok"
          ]
        }
      },
      "required": [
        "status"
      ]
    },
    "ReadyComponent": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "name": {
          "type": "string",
          "minLength": 0,
          "maxLength": 128
        },
        "state": {
          "type": "string",
          "minLength": 0,
          "maxLength": 64
        }
      },
      "required": [
        "name",
        "state"
      ]
    },
    "ReadinessView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "status": {
          "type": "string",
          "enum": [
            "ready",
            "degraded",
            "unready"
          ]
        },
        "components": {
          "type": "array",
          "items": {
            "$ref": "#/$defs/ReadyComponent"
          },
          "minItems": 0,
          "maxItems": 32
        }
      },
      "required": [
        "status",
        "components"
      ]
    },
    "RevocationView": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "revoked": {
          "type": "boolean",
          "const": true
        }
      },
      "required": [
        "revoked"
      ]
    },
    "ReasonRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "reason": {
          "type": "string",
          "minLength": 0,
          "maxLength": 512
        }
      },
      "required": [
        "reason"
      ]
    },
    "CorrectionRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "replacement": {
          "$ref": "#/$defs/MemoryCandidate"
        },
        "reason": {
          "type": "string",
          "minLength": 0,
          "maxLength": 512
        }
      },
      "required": [
        "replacement",
        "reason"
      ]
    },
    "EvaluationRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "holdout_id": {
          "$ref": "#/$defs/Id"
        }
      },
      "required": [
        "holdout_id"
      ]
    },
    "ActivationRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {
        "mode": {
          "type": "string",
          "enum": [
            "limited"
          ]
        }
      },
      "required": [
        "mode"
      ]
    },
    "EmptyRequest": {
      "type": "object",
      "additionalProperties": false,
      "properties": {},
      "required": []
    }
  }
}
)qqschema";
