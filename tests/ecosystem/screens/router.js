import {Text, View} from 'react-native';
import {Link, NativeRouter, Outlet, Route, Routes, useLocation, useNavigate, useParams, useSearchParams} from 'react-router-native';
import {Button} from './controls';

function Layout() {
  const {pathname} = useLocation();
  return (
    <View>
      <Text testID="path">{pathname}</Text>
      <Outlet />
    </View>
  );
}

function Shop() {
  return (
    <Link testID="open_sword" to="/items/sword?color=red">
      <Text>Sword</Text>
    </Link>
  );
}

function Item() {
  const {id} = useParams();
  const [search] = useSearchParams();
  const navigate = useNavigate();
  return (
    <View>
      <Text testID="item">{`${search.get('color')} ${id}`}</Text>
      <Button testID="back" title="Back" onPress={() => navigate(-1)} />
    </View>
  );
}

export default function Router() {
  return (
    <NativeRouter>
      <Routes>
        <Route path="/" element={<Layout />}>
          <Route index element={<Shop />} />
          <Route path="items/:id" element={<Item />} />
        </Route>
      </Routes>
    </NativeRouter>
  );
}
