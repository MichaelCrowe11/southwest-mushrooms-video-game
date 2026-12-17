extends Control
var world: Node3D
var map_rect := Rect2()
var hits: Array[Rect2] = []

func _ready() -> void:
	mouse_filter=Control.MOUSE_FILTER_STOP

func point(p:Vector3) -> Vector2:
	return map_rect.position+Vector2((p.x+38)/76,(p.z+38)/76)*map_rect.size

func _draw() -> void:
	if not is_instance_valid(world):
		return
	draw_rect(Rect2(Vector2.ZERO,size),Color("#061922"))
	var w:=minf(size.x*0.84,size.y*0.72)
	map_rect=Rect2((size.x-w)/2,(size.y-w)/2,w,w)
	draw_rect(map_rect,Color("#264a43"))
	for j in range(9):
		var t:=float(j)/8
		draw_line(map_rect.position+Vector2(t*w,0),map_rect.position+Vector2(t*w,w),Color(1,1,1,0.07))
		draw_line(map_rect.position+Vector2(0,t*w),map_rect.position+Vector2(w,t*w),Color(1,1,1,0.07))
	var font:=ThemeDB.fallback_font
	draw_string(font,Vector2(22,42),"WORLD MAP   •   Select a destination",HORIZONTAL_ALIGNMENT_LEFT,-1,27,Color("#f1dfb9"))
	draw_string(font,Vector2(22,size.y-22),"Tap a region to set a waypoint. Tap elsewhere or press M to close.",HORIZONTAL_ALIGNMENT_LEFT,-1,20,Color("#b8d1d1"))
	hits.clear()
	for i in range(world.LANDMARKS.size()):
		var l:Array=world.LANDMARKS[i]
		var p:=point(l[1])
		var tint:Color=l[3]
		var known:bool=world.visited[i]
		draw_circle(p,16,tint if known else Color("#8b9b9c"))
		draw_arc(p,22,0,TAU,32,tint,2)
		var title:String=l[0] if known else str(l[0])+"  ?"
		draw_string(font,p+Vector2(-60,-29),title,HORIZONTAL_ALIGNMENT_LEFT,-1,19,Color.WHITE)
		draw_string(font,p+Vector2(-60,38),str(l[2]),HORIZONTAL_ALIGNMENT_LEFT,-1,14,Color("#c1d6cd"))
		hits.append(Rect2(p-Vector2(70,45),Vector2(140,90)))
		if i==world.waypoint:
			draw_arc(p,28,0,TAU,32,Color("#fff1aa"),3)
	var player:=point(world.hero.position)
	draw_circle(player,8,Color("#ffffff"))
	draw_arc(player,12,0,TAU,24,Color("#66f8e2"),3)

func _gui_input(event:InputEvent) -> void:
	var click:=false
	var p:=Vector2.ZERO
	if event is InputEventMouseButton and event.pressed and event.button_index==MOUSE_BUTTON_LEFT:
		click=true
		p=event.position
	elif event is InputEventScreenTouch and event.pressed:
		click=true
		p=event.position
	if click:
		for i in range(hits.size()):
			if hits[i].has_point(p):
				world.select_waypoint(i)
				accept_event()
				return
		hide()
		accept_event()
