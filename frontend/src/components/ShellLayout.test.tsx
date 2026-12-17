import { fireEvent, render, screen } from '@testing-library/react'
import { describe, expect, it, vi } from 'vitest'
import ShellLayout from './ShellLayout'

describe('ShellLayout', () => {
  it('renders every module and navigates from the sidebar', () => {
    const navigate = vi.fn()
    render(<ShellLayout page="dashboard" onNavigate={navigate} online><div>Live page</div></ShellLayout>)
    expect(screen.getByText('Core connected')).toBeInTheDocument()
    expect(screen.getByText('Live page')).toBeInTheDocument()
    fireEvent.click(screen.getByRole('button', { name: /CPU Scheduling/i }))
    expect(navigate).toHaveBeenCalledWith('scheduling')
  })
})
