PS: Entries may contain a stroke with undo=false|true only when they are in the beginning of a path. Otherwise undo=false

* When an active stroke is in the middle of the path:
  - Undo: replaces the entry content the stroke before it
  - Redo: replaces the entry content the stroke next to it
* When an active stroke is in the beginning of the path and has undo = false:
  - Undo: marks it as undo=true
  - Redo: replaces the entry content the stroke next to it (if it exists)
* When an active stroke is in the beginning of the path and has undo = true:
  - Undo: does nothing
  - Redo: sets undo=true
* When an active stroke is in the end of the path:
  - Undo: replaces the entry content the stroke before it
  - Redo: does nothing

* New USQ stroke -> Called when a player makes a new stroke
  - New UCS inserted into USQ
  - if: a UCS Entry exists
    - Do nothing
  - if: a UCS Entry does NOT exist
    - Create UCS Entry
    - if: an entry exists for SM
      - if: beginning of path AND undo == true
        - delete the entry!
      - else: (undo == false) beginning or middle or end of path
        - make the SEntry point to the current UCS
    - if: an entry does NOT exist for SM
      - Do nothing

* Drain USQ Stroke -> Called when a UCS is ready to be drained from USQ into SM
  - if: an SEntry exists in SM
    - if: the SEntry does NOT point to this UCS
      - discard the UCS
    - if: the SEntry points to this UCS
      - insert a Stroke into SM and make it active entry (prev stroke index should be the active entry before that)
  - if: an SEntry does NOT exist in SM
    - create an active entry containing the stroke that was just drained
    - make it point to the UCS.next if it is not NULL

* Undo -> called on the USQ structure first
  - if: USQ
    - if: An entry exists
      - if: beginning of path with undo = false
        - Set undo=true
      - if: beginning of path with undo = true
        - Call the SM undo
      - else:
        - Set undo=true for the current stroke
        - Update the entry content to the UCS before it
    - if: An entry doesn't exist
      - Call the SM undo

  - if: SM
    - if: An entry exists
      - beginning of path with undo = false
        - Set undo=true
      - beginning of path with undo = true
        - do nothing
      - else:
        - Set undo=true for the current stroke
        - Update the entry content to the stroke before it

* Redo -> called on the SM structure first
  - if: SM
    - if: An entry exists
      - if: end of the path
        - call redo on USQ
      - if: beginning of path with undo = true
        - Set undo=false
      - else: (beginning of path OR middle of list) with undo = false
        - Set the next stroke in path to have undo = false
        - Update the entry content to the stroke next in path
    - if: An entry doesn't exist
      - call redo on USQ
  
  - if: USQ
    - if: An entry exists
      - if: end of the path
        - do nothing
      - if: beginning of path with undo = true
        - Set undo=false
      - if: beginning or middle of path with undo = false
        - Update the entry content to the UCS next in path
    - if: An entry doesn't exist
      - do nothing
  
