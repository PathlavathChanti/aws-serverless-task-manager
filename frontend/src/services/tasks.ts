import { apiRequest } from './aws'

export type Status = 'PENDING' | 'IN_PROGRESS' | 'COMPLETED'
export type Priority = 'LOW' | 'MEDIUM' | 'HIGH'

export interface Task {
  taskId: string
  title: string
  description: string
  priority: Priority
  status: Status
  createdAt: string
  updatedAt: string
}

export type Draft = Pick<Task,
  'title' | 'description' | 'priority' | 'status'>

export const tasks = {
  async list(): Promise<Task[]> {
    const result = await apiRequest('GET', '/tasks')
    return result.tasks
  },

  async save(draft: Draft, existing?: Task): Promise<Task> {
    const payload = {
      title: draft.title,
      description: draft.description,
      priority: draft.priority
    }

    if (existing) {
      const result = await apiRequest(
        'PUT',
        '/tasks/' + encodeURIComponent(existing.taskId),
        { ...payload, status: draft.status }
      )
      return result.task
    }

    const result = await apiRequest(
      'POST', '/tasks', payload
    )
    return result.task
  },

  async remove(id: string): Promise<void> {
    await apiRequest(
      'DELETE', '/tasks/' + encodeURIComponent(id)
    )
  }
}
